#include "game.cpp.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "hands_storing.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "evalplayer.hpp"

using std::array;

Card EvalPlayer::play_turn(const GameRound& state, std::array<int, 4> hands_size, CardSet playable)
{
	if (playable.size() == 1) {
		return RandomPlayer::play_turn(state, hands_size, playable);
	}
	auto result = playable.front();
	double best_val = std::numeric_limits<double>::min();
	for (auto const played: playable) {
		static_cast<GameRound&>(m_test_game) = state;

		// play our selected card
		m_test_game.do_play(played);
		m_test_game.close_turn();

		if (m_test_game.trick().size() == PlayerId::ALL.size()) {
			m_test_game.close_trick();
		}

		auto stat_tens = torch::zeros({1, HandsStoring::NB_CARDSETS, NB_CARDS});
		stat_tens.index({0}) += m_test_game;
		stat_tens = stat_tens.to(m_dev);
		auto const& expectation = m_evaluator.forward({stat_tens});
		auto const& exptsr = expectation.toTensor().to(torch::Device("cpu"));
		auto const& ex_id = m_test_game.player().team() == m_id.team() ? 0 : 1;
		auto const& diff = (exptsr.index({0, ex_id}) - exptsr.index({0, (ex_id + 1) % 2}));
		auto const& val = diff.item().to<double>();
		if (val > best_val) {
			best_val = val;
			result = played;
		}
	}
	RandomPlayer::play_turn(state, hands_size, playable);
	return result;
}
