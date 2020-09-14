#pragma once

#include <array>
#include <random>

#include "game_info.hpp"

class DynamicPlayer;

template <typename P = DynamicPlayer>
class Game
{
	std::mt19937 m_rand = std::mt19937(std::random_device()());

	std::array<P, 4> m_players = {SOUTH, EAST, NORTH, WEST};

public:
	P& player(PlayerId id) { return m_players[id.id()]; }

	const P& player(PlayerId id) const { return m_players[id.id()]; }

	std::array<int, 2> playGame(int max_score = 1500, int max_rounds = -1);

	Auction runAuctions(PlayerId, std::array<CardSet, 4>, std::array<int, 2> score);

	Bid runBid(PlayerId);

	/** Plays a full round
	 * \param auction the auction selected during the bidding phase
	 * \param starter the player starting the first hand of the round
	 * \param hands the hands of each of the 4 players
	 * \param game_score the score of each of the 2 teams
	 * \returns the cards collected by each of the 2 teams
	 */
	std::array<CardList, 2> playRound(
			Auction auction, PlayerId starter, std::array<CardSet, 4> hands, std::array<int, 2>& game_score);

	inline TrickInfo playTrick(Auction, std::array<CardSet, 4>&, PlayerId, std::array<int, 2>&);

	inline Card playTurn(Auction, std::array<CardSet, 4>&, CardList&, PlayerId);
};
