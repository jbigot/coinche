#include <chrono>
#include <iostream>

#include "monte_carlo_player.hpp"
#include "range.hpp"

using namespace std;
using namespace std::chrono;
/* TODO
Card MonteCarloPlayer::play_turn(CardSet, array<int, 4>, CardList real_trick, CardSet playable)
{
	const std::chrono::steady_clock::time_point start_time = std::chrono::steady_clock::now();
	int nb_runs = 0;
	array<long, 8> won = {0};
	auto best_play = 0;
	const auto max_duration = (playable.size() - 1) / 8.;
	while (duration_cast<duration<double>>(steady_clock::now() - start_time).count() < max_duration) {
		int runs_batch_size = 1;
		if (nb_runs > 0) {
			const auto current_duration = duration_cast<duration<double>>(steady_clock::now() - start_time).count();
			const auto run_per_sec = nb_runs / current_duration;
			runs_batch_size = ((max_duration-current_duration)*run_per_sec)*.95+1;
		}
		for (auto _: view::iota(0, runs_batch_size)) {
			auto play_id = 0;
			for (auto played: playable) {
                static_cast<GameRound&>(m_test_game) = m_state;
				auto hands = m_state.hands();
				auto trick = real_trick;
				auto player = m_id;
				auto round_score = m_round_score;
				auto trick_starter = m_id - trick.size();

				// play our selected card
				trick.push_back(played);
				hands[player.id()].erase(played);

				// finish the current trick
				while (trick.size() < 4) {
					m_test_game.play_turn(m_auction.trump, hands, trick, ++player);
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
					trick_starter = m_test_game.play_trick(m_auction, hands, trick_starter, round_score).winner;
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
		nb_runs += runs_batch_size;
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
*/
