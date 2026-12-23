#include <chrono>
#include <iostream>

#include "monte_carlo_player.hpp"
#include "range.hpp"

using namespace std;
using namespace std::chrono;

Card MonteCarloPlayer::play_turn(GameRound const& state, std::array<int, 4>, CardSet playable)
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
			runs_batch_size = ((max_duration - current_duration) * run_per_sec) * .95 + 1;
		}
		for (auto _: view::iota(0, runs_batch_size)) {
			auto play_id = 0;
			for (auto played: playable) {
				static_cast<GameRound&>(m_test_game) = state;

				// play our selected card, then let random players finish the round
				m_test_game.do_play(played);
				m_test_game.close_turn();
				while (m_test_game.trick().size() < PlayerId::ALL.size()) {
					m_test_game.play_turn();
				}
				m_test_game.close_trick();
				while (!m_test_game.hands()[0].empty()) {
					m_test_game.play_trick();
				}
				auto const& round_score = m_test_game.points();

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
	for (auto play_id: view::iota(0u, playable.size())) {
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
