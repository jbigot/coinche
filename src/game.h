#pragma once

#include <array>
#include <random>

#include "game_info.h"
#include "polymorphic_forwarder_player.h"
#include "random_player.h"

using namespace std;

template< class P = PolymorphicForwarderPlayer >
class Game:
		public GameInfo
{
public:
	mutable mt19937 m_rand;

	mutable array<P, 4> players;

	Game();

	void run();

};

template< class P = PolymorphicForwarderPlayer >
class Round:
		public RoundInfo
{
	static constexpr array<int, 9> BIDS = { 80, 90, 100, 110, 120, 130, 140, 150, 160 };

public:
	const Game<P>& game;
	
	Round ( const Game<P>& g, PlayerId p, CardList&& deck );

};

template< class P = PolymorphicForwarderPlayer >
class Trick:
		public TrickInfo
{
public:
	const Round<P>& round;
	
	Trick ( const Round<P>& g, PlayerId p );

};

template< class P = PolymorphicForwarderPlayer >
class Turn:
		public TurnInfo
{
public:
	const Trick<P>& trick;
	
	Turn ( const Trick<P>& g, PlayerId p );

};

extern template class Game<PolymorphicForwarderPlayer>;

extern template class Game<RandomPlayer>;
