#include "game.cpp.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "evalplayer.hpp"

using std::array;
using torch::Tensor;

namespace ti = torch::indexing;

Card EvalPlayer::play_turn(const GameRound& state, std::array<int, 4> hands_size, CardSet playable)
{
	if (playable.size() == 1) {
		return RandomPlayer::play_turn(state, hands_size, playable);
	}

	auto const& subslice = ti::Slice(0, playable.size());

	m_coefs = m_coefs.to(m_cpu);
	m_tensor = m_tensor.to(m_cpu);

	m_tensor.index({subslice}).zero_();
	for (int playable_id = 0; auto played: playable) {
		static_cast<GameRound&>(m_test_game) = state;

		// play our selected card
		m_test_game.do_play(played);
		m_test_game.close_turn();

		if (m_test_game.trick().size() == PlayerId::ALL.size()) {
			// the winner of the trick plays next: evaluate from their side
			m_test_game.close_trick();
			m_test_game.setup_trick();
		}
		m_coefs.index({playable_id}) = m_test_game.player().team() == m_id.team() ? 1 : -1;

		m_tensor.index({playable_id}) += m_test_game;
		++playable_id;
	}
	auto const coefs = m_coefs.index({subslice}).to(m_dev).view({playable.size(), 1});
	auto const input = m_tensor.index({subslice}).to(m_dev);
	auto const expectation = m_evaluator.forward({input}).toTensor() * coefs;
	auto const expval = expectation.index({ti::Slice(), 0}) - expectation.index({ti::Slice(), 1});
	auto const expbest = expval.argmax().to(m_cpu).item<int>();
	auto result = playable.begin();
	for ([[maybe_unused]] auto const& _: view::iota(0, expbest)) {
		++result;
	}
	return *result;
}
