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

using std::array;

Card EvalPlayer::play_turn(const GameRound& state, std::array<int, 4> hands_size, CardSet playable)
{
	if (playable.size() == 1) {
		return playable.front();
	}
	auto result = playable.front();
	double best_diff = std::numeric_limits<double>::min();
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
		auto const sign = m_test_game.player().team() == m_id.team() ? 1 : -1;
		auto const diff = sign * (expectation[0] - expectation[1]).item().to<double>();
		if (diff > best_diff) {
			best_diff = diff;
			result = played;
		}
	}
	RandomPlayer::play_turn(state, hands_size, playable);
	return result;
}

void EvalPlayer::on_round_played(std::array<CardList, 2> tricks, std::array<int, 2> round_score,
		Team winner, std::array<int, 2> game_score)
{
	++m_rounds_played;
	if (winner == m_id.team()) {
		++m_rounds_won;
	}
	RandomPlayer::on_round_played(tricks, round_score, winner, game_score);
}

#include "game.cpp.hpp"

template class Game<EvalPlayer>;
