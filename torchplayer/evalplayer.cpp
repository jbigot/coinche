#include "game.cpp.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "hands_storing.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "evalplayer.hpp"

namespace t = torch;
namespace ti = torch::indexing;
namespace tjit = t::jit;
namespace tscrpt = tjit::script;

Card EvalPlayer::play_turn(const GameRound& state, std::array<int, 4> hands_size, CardSet playable)
{
	if (playable.size() == 1) {
		return playable.front();
	}
	auto result = playable.front();
	double best_diff = -999999;
	for (auto const played: playable) {
		static_cast<GameRound&>(m_test_game) = state;

		// play our selected card
		m_test_game.do_play(played);
		m_test_game.close_turn();

		if (m_test_game.trick().size() == PlayerId::ALL.size()) {
			m_test_game.close_trick();
		}

		auto stat_tens = t::zeros({HandsStoring::NB_CARDSETS, NB_CARDS});
		add_to_tensor(stat_tens, m_test_game);
		auto const expectation = m_evaluator.forward({stat_tens}).toTensor();
		auto const diff = (expectation[0] - expectation[1]).item().to<double>();
		if (diff > best_diff) {
			best_diff = diff;
			result = played;
		}
	}
	return result;
}

#include "game.cpp.hpp"

template class Game<EvalPlayer>;
