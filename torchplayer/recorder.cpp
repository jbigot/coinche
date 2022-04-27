#include <iostream>
#include <string>

#include "game.hpp"
#include "hands_storing.hpp"
#include "tensorize.hpp"

namespace ti = torch::indexing;
namespace td = torch::data;
namespace ch = std::chrono;

using torch::save;
using torch::Tensor;

long constexpr NB_TRAINING_ROUNDS = 300000;
long constexpr NB_TESTING_ROUNDS = 10000;
long constexpr NB_ROUNDS = NB_TRAINING_ROUNDS + NB_TESTING_ROUNDS;
long constexpr MINIBATCH_SIZE = 10000;
long constexpr NB_MINIBATCH = (NB_ROUNDS + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

int main(int argc, char* argv[])
{
	auto const start_time = ch::steady_clock::now();

	Tensor hand_batches = torch::zeros({NB_ROUNDS, NB_CARDS, HandsStoring::NB_CARDSETS, CardSet(true).size()});
	Tensor expectations = torch::empty({NB_ROUNDS, NB_CARDS, Team::ALL.size()});

	std::cout << "computation start" << std::endl;
	int rnb = 0;
#pragma omp parallel for
	for (auto mnb = 0; mnb < NB_MINIBATCH; ++mnb) {
#pragma omp critical
		std::cout << "minibatch #" << rnb++ << "/" << NB_MINIBATCH << std::endl;
		Game<HandsStoring> g;
		auto const mnb_st = mnb * MINIBATCH_SIZE;
		auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, NB_ROUNDS);
		for (auto const pp: PlayerId::ALL) {
			g.player(pp).m_hand_batches = hand_batches.index({ti::Slice(mnb_st, mnb_end),
					ti::Slice(pp.id() * GameRound::NB_TRICKS, (pp.id() + 1) * GameRound::NB_TRICKS)});
			g.player(pp).m_expectation_batches = expectations.index({ti::Slice(mnb_st, mnb_end),
					ti::Slice(pp.id() * GameRound::NB_TRICKS, (pp.id() + 1) * GameRound::NB_TRICKS)});
		}
		g.play_game(std::numeric_limits<int>::max(), MINIBATCH_SIZE);
	}
	save(hand_batches.index({ti::Slice(0, NB_TRAINING_ROUNDS)}).clone().detach(), "training-data.pt");
	save(expectations.index({ti::Slice(0, NB_TRAINING_ROUNDS)}).clone().detach(), "training-targets.pt");
	save(hand_batches.index({ti::Slice(NB_TRAINING_ROUNDS)}).clone().detach(), "testing-data.pt");
	save(expectations.index({ti::Slice(NB_TRAINING_ROUNDS)}).clone().detach(), "testing-targets.pt");

	double duration = ch::duration_cast<ch::duration<double>>(ch::steady_clock::now() - start_time).count();
	std::cerr << (NB_ROUNDS / duration) << " rounds/s : " << hand_batches.size(0) << " => " << duration << "s"
			  << std::endl;
}
