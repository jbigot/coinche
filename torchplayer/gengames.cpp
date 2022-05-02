#include <iostream>
#include <string>
#include <vector>

#include "game.hpp"
#include "hands_storing.hpp"
#include "tensorize.hpp"

#include "gengames.hpp"

namespace ti = torch::indexing;
namespace td = torch::data;
namespace ch = std::chrono;

using torch::save;
using torch::Tensor;

long constexpr MINIBATCH_SIZE = 4000;

void gengames(Tensor hand_batches, Tensor expectations)
{
	auto const nb_rounds = hand_batches.size(0);
	auto const nb_minibatches = (nb_rounds + MINIBATCH_SIZE - 1) / MINIBATCH_SIZE;

	int rnb = 0;
#pragma omp parallel
	{
		Game<HandsStoring> gg;
#pragma omp for
		for (auto mnb = 0; mnb < nb_minibatches; ++mnb) {
			auto const mnb_beg = mnb * MINIBATCH_SIZE;
			auto const mnb_end = std::min((mnb + 1) * MINIBATCH_SIZE, nb_rounds);
#pragma omp critical
			{
				if (rnb % 10 == 0) {
					std::cout << " * Generating minibatch #" << rnb << "/" << nb_minibatches << std::endl;
				}
				rnb++;
			}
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
