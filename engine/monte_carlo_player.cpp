#include <chrono>
#include <iostream>

#include "monte_carlo_player.hpp"
#include "range.hpp"

using namespace std;
using namespace std::chrono;

Card MonteCarloPlayer::play_turn(CardSet, array<int, 4>, CardList real_trick, CardSet playable)
{
	std::chrono::steady_clock::time_point start_time = std::chrono::steady_clock::now();
	array<long, 8> won = {0};
	auto best_play = 0;
	while (duration_cast<duration<double>>(steady_clock::now() - start_time).count() < ((playable.size()-1) / 8.)) {
		auto play_id = 0;
		for (auto played: playable) {
			auto hands = m_hands;
			auto trick = real_trick;
			auto player = m_id;
			auto round_score = m_round_score;
			auto trick_starter = m_id - trick.size();

			// play our selected card
			trick.push_back(played);
			hands[player.id()].erase(played);

			// finish the current trick
			while (trick.size() < 4) {
				m_test_game.playTurn(m_auction, hands, trick, ++player);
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
				// the next trick starter is the one that won this one
				trick_starter = m_test_game.playTrick(m_auction, hands, trick_starter, round_score).winner;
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
	for (auto play_id: view::iota<int>(0, playable.size())) {
		if (won[play_id] > won[best_play]) {
			best_play = play_id;
		}
	}
	auto selected = playable.begin();
	for (auto _: view::iota(0, best_play)) {
		++selected;
	}
	return *selected;
}
