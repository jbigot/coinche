#include <iostream>

#include "game.hpp"
#include "hands_storing.hpp"
#include "tensorize.hpp"

namespace t = torch;
namespace ti = torch::indexing;
namespace td = torch::data;
namespace ch = std::chrono;

using torch::Tensor;

int main()
{
	int nb_rounds = 0;
	double duration = 10;
	Tensor hand_batches;
	Tensor expectations;
	do {
		nb_rounds = 1 + 1.01 * nb_rounds * (10 / duration);
		Game<HandsStoring> g;
		hand_batches = torch::zeros({nb_rounds, NB_CARDS, HandsStoring::NB_CARDSETS, CardSet(true).size()},
				torch::TensorOptions().dtype(torch::kFloat64));
		expectations =
				torch::empty({nb_rounds, NB_CARDS, Team::ALL.size()}, torch::TensorOptions().dtype(torch::kFloat64));

		for (auto const pp: PlayerId::ALL) {
			g.player(pp).m_hand_batches = hand_batches.index(
					{ti::Slice(), ti::Slice(pp.id() * GameRound::NB_TRICKS, (pp.id() + 1) * GameRound::NB_TRICKS)});
			g.player(pp).m_expectation_batches = expectations.index(
					{ti::Slice(), ti::Slice(pp.id() * GameRound::NB_TRICKS, (pp.id() + 1) * GameRound::NB_TRICKS)});
		}
		auto const start_time = ch::steady_clock::now();
		g.play_game(std::numeric_limits<int>::max(), nb_rounds);
		td::Example<> batch{hand_batches.detach(), expectations.detach()};
		duration = ch::duration_cast<ch::duration<double>>(ch::steady_clock::now() - start_time).count();
		std::cerr << (nb_rounds / duration) << " rounds/s : " << hand_batches.size(0) << " => " << duration << "s"
				  << std::endl;
	} while (duration < 10);
	t::save(hand_batches, "training-data.pt");
	t::save(expectations, "training-targets.pt");
}
