#pragma once

#include <array>
#include <random>

#include "dynamic_player.h"
#include "game_info.h"
#include "random_player.h"

using namespace std;

template < typename P = DynamicPlayer >
class Game
{
	mt19937 m_rand = mt19937(random_device()());

	array<P, 4> m_players = {SOUTH, EAST, NORTH, WEST};

public:
	P& player(int id) { return m_players[id]; }

	const P& player(int id) const { return m_players[id]; }

	array<int, 2> playGame ( int max_score = 1500 );

	Auction runAuctions ( PlayerId, array<CardSet, 4>, array<int, 2> score  );

	Bid runBid ( PlayerId );

	array<CardList, 2> playRound ( Auction, PlayerId, array<CardSet, 4>, array<int, 2>& );

	inline TrickInfo playTrick ( Auction, array<CardSet, 4>&, PlayerId, array<int, 2>& );

	inline Card playTurn ( Auction, array<CardSet, 4>&, CardList&, PlayerId );

};

extern template class Game<DynamicPlayer>;

extern template class Game<RandomPlayer>;
