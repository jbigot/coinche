#pragma once

#include <array>
#include <random>

#include "dynamic_player.hpp"
#include "game_info.hpp"
#include "random_player.hpp"

template <typename P = DynamicPlayer>
class Game
{
	std::mt19937 m_rand = std::mt19937(std::random_device()());

	std::array<P, 4> m_players = {SOUTH, EAST, NORTH, WEST};

  public:
	P& player(int id)
	{
		return m_players[id];
	}

	const P& player(int id) const
	{
		return m_players[id];
	}

	std::array<int, 2> playGame(int max_score = 1500);

	Auction runAuctions(
			PlayerId, std::array<CardSet, 4>, std::array<int, 2> score);

	Bid runBid(PlayerId);

	std::array<CardList, 2> playRound(
			Auction, PlayerId, std::array<CardSet, 4>, std::array<int, 2>&);

	inline TrickInfo playTrick(
			Auction, std::array<CardSet, 4>&, PlayerId, std::array<int, 2>&);

	inline Card playTurn(Auction, std::array<CardSet, 4>&, CardList&, PlayerId);
};

extern template class Game<DynamicPlayer>;

extern template class Game<RandomPlayer>;
