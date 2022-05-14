#include "game.cpp.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "hands_storing.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "evalplayer.hpp"

using std::array;
using torch::Device;
using torch::jit::Module;

namespace {

int eval(const GameRound& state, Team tid, Module& evaluator, Device dev)
{
	auto stat_tens = torch::zeros({1, HandsStoring::NB_CARDSETS, NB_CARDS});
	stat_tens.index({0}) += state;
	auto const& expect = evaluator.forward({stat_tens.to(dev)});
	auto const& expval = expect.toTensor().to(torch::Device("cpu")).item<int>();
	return ((state.player().team() == tid) * 2 - 1) * expval;
}

} // namespace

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

		// evaluate the result
		auto const& val = eval(m_test_game, m_id.team(), m_evaluator, m_dev);

		// select our best move yet
		if (val > best_val) {
			best_val = val;
			result = played;
		}
	}
	return result;
}
