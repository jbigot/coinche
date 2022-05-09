#include <iostream>
#include <string>
#include <vector>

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

long constexpr MINIBATCH_SIZE = 128;

void gengames(Tensor hand_batches, Tensor expectations)
{
	auto const nb_rounds = hand_batches.size(0);
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel
	{
		Game<TraitsPlayer<RandomPlayer, HandsStoring>> gg;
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

	hand_batches.detach_();
	expectations.detach_();
}

void gengames_nn(Tensor hand_batches, Tensor expectations, Module nn, torch::Device dev)
{
	auto const nb_rounds = hand_batches.size(0);
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel
	{
#ifdef USE_CUDA
		auto stream = torch::cuda::getCurrentCUDAStream();
#pragma omp critical(PYCOINCHE_EVALUATOR)
		stream = torch::cuda::getStreamFromPool();
#pragma omp critical(PYCOINCHE_EVALUATOR)
		setCurrentCUDAStream(stream);
#endif
		Game<TraitsPlayer<EvalPlayer, HandsStoring>> gg;
		for (auto const pp: PlayerId::ALL) {
#pragma omp critical(PYCOINCHE_EVALUATOR)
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

	hand_batches.detach_();
	expectations.detach_();
}

double eval_nn(long const nb_rounds, Module& nn, torch::Device dev)
{
	long played = 0;
	long won = 0;
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

#pragma omp parallel reduction(+ : played, won)
	{
#ifdef USE_CUDA
		auto stream = torch::cuda::getCurrentCUDAStream();
#pragma omp critical(PYCOINCHE_EVALUATOR)
		stream = torch::cuda::getStreamFromPool();
#pragma omp critical(PYCOINCHE_EVALUATOR)
		setCurrentCUDAStream(stream);
#endif
		Game gg;
		auto& counting = gg.player(PlayerId::NORTH).init<TraitsPlayer<EvalPlayer, WinCounting>>();
#pragma omp critical(PYCOINCHE_EVALUATOR)
		counting.evaluator(nn, dev);
		auto south = gg.player(PlayerId::SOUTH).init<EvalPlayer>();
#pragma omp critical(PYCOINCHE_EVALUATOR)
		south.evaluator(nn, dev);
		gg.player(PlayerId::EAST).init<RandomPlayer>();
		gg.player(PlayerId::WEST).init<RandomPlayer>();
#pragma omp for
		for (auto mnb = 0; mnb < nb_minibatches; ++mnb) {
			auto const mnb_beg = mnb * MINIBATCH_SIZE;
			auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, nb_rounds);
			gg.play_game(std::numeric_limits<int>::max(), mnb_end - mnb_beg);
			won += counting.rounds_won();
			played += counting.rounds_played();
		}
	}
	if (played != nb_rounds) {
		std::cerr << "Requested play of " << nb_rounds << " but only " << played << " were played ("
				  << won << " won)" << std::endl;
	}
	return static_cast<double>(won) / static_cast<double>(played);
}
