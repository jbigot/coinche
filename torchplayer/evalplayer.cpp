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

		m_tensor.zero_();
		m_tensor.index({0}) += m_test_game;
		auto const& expectation = m_evaluator.forward({m_tensor.to(m_dev)});
		auto const& exptsr = expectation.toTensor().to(torch::Device("cpu"));
		auto const& ex_id = m_test_game.player().team() != m_id.team();
		auto const& diff = (exptsr.index({0, ex_id}) - exptsr.index({0, (ex_id + 1) % 2}));
		auto const& val = diff.item<double>();
		if (val > best_val) {
			best_val = val;
			result = played;
		}
	}
	return result;
}
