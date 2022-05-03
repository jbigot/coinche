#include "game.cpp.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "evalplayer.hpp"

namespace t = torch;
namespace ti = torch::indexing;

Card EvalPlayer::play_turn(const GameRound& state, std::array<int, 4> hands_size, CardSet playable)
{
	for (auto played: playable) {
		static_cast<GameRound&>(m_test_game) = state;

		// play our selected card
		m_test_game.do_play(played);
		m_test_game.close_turn();

		if (m_test_game.trick().size() == PlayerId::ALL.size()) {
			m_test_game.close_trick();
		}

		// detect the card winning the trick (the next trick starter)
		auto winner_id = 0;
		CardLess card_cmp(m_auction.trump);
		for (auto test_id: view::iota(1, 4)) {
			if (card_cmp(trick[winner_id], trick[test_id])) {
				winner_id = test_id;
			}
		}
		trick_starter = trick_starter + winner_id;

		// collect the trick
		round_score[trick_starter.team().id()] = accumulate(trick.begin(),
				trick.end(),
				round_score[trick_starter.team().id()],
				[this](int s, Card c) {
					if (c.suit() == m_auction.trump)
						return s + c.value().trump_points();
					else
						return s + c.value().points();
				});

		// 10 de der
		if (hands[0].empty()) {
			round_score[trick_starter.team().id()] += 10;
		}

		// play all remaining tricks
		while (hands[0].size()) {
			m_test_game.play_trick();
			// the next trick starter is the one that won this one
			trick_starter = m_test_game.trick_starter();
		}

		Team winning_team = m_auction.taker.team() + 1;
		if (round_score[m_auction.taker.team().id()] >= Bid::VALUES[m_auction.value]) {
			winning_team = m_auction.taker.team();
		}
		if (m_id.team() == winning_team) {
			++won[play_id];
		}
		++play_id;
	}
}
