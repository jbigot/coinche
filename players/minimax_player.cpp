#include <algorithm>
#include <cassert>

#include "game_round.hpp"

#include "minimax_player.hpp"

using namespace std;

Card MinimaxPlayer::play_turn(GameRound const& state, std::array<int, 4>, CardSet)
{
	return evaluate(state, 33, {0, 0}).card();
}

MinimaxPlayer::PlayResult MinimaxPlayer::evaluate(const GameRound& game, int depth, array<int, 2> range)
{
	// all the points of a round: the cards, and the 10 of the last trick
	static constexpr int ROUND_POINTS = 162;

	if (game.finished() || depth == 0) {
		return {Card{}, game.points()};
	}
	auto const team_id = game.player().team().id();
	auto const other_id = (team_id + 1) % 2;
	assert(range[0] + range[1] < ROUND_POINTS);
	PlayResult best_result{Card{}, {-1, -1}};
	for (auto play: game.playable()) {
		auto const score = evaluate(GameRound(game).play_turn(play), depth - 1, range).score();
		if (score[team_id] > best_result.score()[team_id]) {
			best_result = {play, score};
			range[team_id] = max(range[team_id], score[team_id]);
			// the other team can already get range[other_id] elsewhere: it won't come here
			if (range[team_id] + range[other_id] >= ROUND_POINTS) {
				break;
			}
		}
	}
	return best_result;
}
