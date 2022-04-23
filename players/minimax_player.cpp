#include <algorithm>
#include <cassert>

#include "game_round.hpp"

#include "minimax_player.hpp"

using namespace std;

Card MinimaxPlayer::play_turn(CardSet, std::array<int, 4>, CardList trick, CardSet playable)
{
	return evaluate(m_state, 33, {0,0}).card();
}

MinimaxPlayer::PlayResult MinimaxPlayer::evaluate(const GameRound& game, int depth, array<int, 2> range)
{
	PlayResult best_result { Card{}, game.points() };
	if ( game.finished() ) {
		return best_result;
	}
	if ( depth == 0 ) {
		return best_result;
	}
	auto team_id = (game.trick_starter() + game.trick().size()).team().id();
	if (range[team_id] + game.points()[(team_id+1)%2] >= 162) {
		return best_result;
	}
	assert(range[0] + range[1] <= 162);
	for (auto play: game.playable()) {
		auto result = evaluate(GameRound(game).play_turn(play), depth-1, range);
		auto score = result.score()[team_id];
		if (score > best_result.score()[team_id]) {
			best_result = result;
			if (score > range[team_id]) {
				range[team_id] = score;
			}
			if (range[0] + range[1] >= 162) {
				return best_result;
			}
			if (range[team_id] + game.points()[(team_id+1)%2] >= 162) {
				return best_result;
			}
		}
	}
	return best_result;
}
