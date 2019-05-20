#pragma once

#include <array>
#include <random>

#include "game_info.h"
#include "polymorphic_forwarder_player.h"
#include "random_player.h"

using namespace std;

template < typename P = PolymorphicForwarderPlayer >
class Game
{
public:
	mutable mt19937 m_rand = mt19937(random_device()());

	mutable array<P, 4> players = {SOUTH, EAST, NORTH, WEST};

	GameInfo playGame ();

	RoundInfo playRound ( const GameInfo& game, PlayerId p, CardList&& deck );

	TrickInfo playTrick ( const GameInfo& game, const RoundInfo& round, PlayerId p );

	TurnInfo playTurn ( const GameInfo& game, const RoundInfo& round, const TrickInfo& trick, PlayerId p );

};

extern template class Game<PolymorphicForwarderPlayer>;

extern template class Game<RandomPlayer>;
