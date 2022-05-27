#include <iostream>
#include <string>
#include <vector>

#ifdef USE_CUDA
#include <ATen/cuda/CUDAContext.h>
#include <c10/cuda/CUDAGuard.h>
#endif

#include "evalplayer.hpp"
#include "game.hpp"
#include "hands_storing.hpp"
#include "tensorize.hpp"
#include "traits_player.hpp"
#include "wincounting.hpp"

#include "gengames.hpp"


namespace ti = torch::indexing;
namespace td = torch::data;
namespace ch = std::chrono;

using torch::save;
using torch::Tensor;
using torch::jit::script::Module;
#ifdef USE_CUDA
using c10::Stream;
using c10::cuda::getCurrentCUDAStream;
using c10::cuda::getStreamFromPool;
using c10::cuda::OptionalCUDAStreamGuard;
#endif

long constexpr MINIBATCH_SIZE = 16;

void gengames(Tensor hand_batches, Tensor expectations)
{
	torch::cuda::is_available();
	auto const nb_rounds = hand_batches.size(0);
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel
	{
		Game<TraitsPlayer<RandomPlayer, HandsStoring>> gg;
#pragma omp for schedule(dynamic)
		for (auto mnb = 0; mnb < nb_minibatches; ++mnb) {
			auto const mnb_beg = mnb * MINIBATCH_SIZE;
			auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, nb_rounds);
			auto const mnb_slice = ti::Slice(mnb_beg, mnb_end);
			for (auto const pp: PlayerId::ALL) {
				auto const pp_beg = pp.id() * GameRound::NB_TRICKS;
				auto const pp_end = pp_beg + GameRound::NB_TRICKS;
				auto const pp_slice = ti::Slice(pp_beg, pp_end);
				gg.player(pp).m_hand_batches = hand_batches.index({mnb_slice, pp_slice});
				gg.player(pp).m_expectation_batches = expectations.index({mnb_slice, pp_slice});
			}
			gg.play_game(std::numeric_limits<int>::max(), mnb_end - mnb_beg);
		}
	}
}

void gengames_nn(Tensor hand_batches, Tensor expectations, Module nn, torch::Device dev)
{
	auto const nb_rounds = hand_batches.size(0);
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel
	{
#ifdef USE_CUDA
		OptionalCUDAStreamGuard guard;
#pragma omp critical
		{
			Stream str = getStreamFromPool();
			guard.reset_stream(str);
		}
#endif
		Game<TraitsPlayer<EvalPlayer, HandsStoring>> gg;
		for (auto const pp: PlayerId::ALL) {
			gg.player(pp).evaluator(nn, dev);
		}
#pragma omp for
		for (auto mnb = 0; mnb < nb_minibatches; ++mnb) {
			auto const mnb_beg = mnb * MINIBATCH_SIZE;
			auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, nb_rounds);
			auto const mnb_slice = ti::Slice(mnb_beg, mnb_end);
			for (auto const pp: PlayerId::ALL) {
				auto const pp_beg = pp.id() * GameRound::NB_TRICKS;
				auto const pp_end = pp_beg + GameRound::NB_TRICKS;
				auto const pp_slice = ti::Slice(pp_beg, pp_end);
				gg.player(pp).m_hand_batches = hand_batches.index({mnb_slice, pp_slice});
				gg.player(pp).m_expectation_batches = expectations.index({mnb_slice, pp_slice});
			}
			gg.play_game(std::numeric_limits<int>::max(), mnb_end - mnb_beg);
		}
	}
}

double eval_nn(long const nb_rounds, Module& nn, torch::Device dev)
{
	long won = 0;
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel reduction(+ : won)
	{
#ifdef USE_CUDA
		OptionalCUDAStreamGuard guard;
#pragma omp critical
		{
			Stream str = getStreamFromPool();
			guard.reset_stream(str);
		}
#endif
		Game gg;
		auto& counting = gg.player(PlayerId::NORTH).init<TraitsPlayer<EvalPlayer, WinCounting>>();
		counting.evaluator(nn, dev);
		auto& south = gg.player(PlayerId::SOUTH).init<EvalPlayer>();
		south.evaluator(nn, dev);
		gg.player(PlayerId::EAST).init<RandomPlayer>();
		gg.player(PlayerId::WEST).init<RandomPlayer>();
#pragma omp for
		for (auto mnb = 0; mnb < nb_minibatches; ++mnb) {
			auto const mnb_beg = mnb * MINIBATCH_SIZE;
			auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, nb_rounds);
			gg.play_game(std::numeric_limits<int>::max(), mnb_end - mnb_beg);
			won += counting.rounds_won();
		}
	}
	return static_cast<double>(won) / static_cast<double>(nb_rounds);
}

double eval_vs(long const nb_rounds, Module nn1, Module nn2, torch::Device dev)
{
	long won = 0;
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel reduction(+ : won)
	{
#ifdef USE_CUDA
		OptionalCUDAStreamGuard guard;
#pragma omp critical
		{
			Stream str = getStreamFromPool();
			guard.reset_stream(str);
		}
#endif
		Game gg;
		auto& north = gg.player(PlayerId::NORTH).init<EvalPlayer>();
		north.evaluator(nn1, dev);
		auto& south = gg.player(PlayerId::SOUTH).init<TraitsPlayer<EvalPlayer, WinCounting>>();
		south.evaluator(nn1, dev);
		auto& east = gg.player(PlayerId::EAST).init<EvalPlayer>();
		east.evaluator(nn2, dev);
		auto& west = gg.player(PlayerId::WEST).init<EvalPlayer>();
		west.evaluator(nn2, dev);
#pragma omp for
		for (auto mnb = 0; mnb < nb_minibatches; ++mnb) {
			auto const mnb_beg = mnb * MINIBATCH_SIZE;
			auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, nb_rounds);
			gg.play_game(std::numeric_limits<int>::max(), mnb_end - mnb_beg);
			won += south.rounds_won();
		}
	}
	return static_cast<double>(won) / static_cast<double>(nb_rounds);
}
