#pragma once

#include <array>
#include <random>

#include "game_info.h"

using namespace std;

class PolymorphicForwarderPlayer;

template< class P = PolymorphicForwarderPlayer >
class Game:
		public GameInfo
{
public:
	mt19937 m_rand;

	Game();

	array<P, 4> players;

	void run();

};

template< class P = PolymorphicForwarderPlayer >
class Round:
		public RoundInfo
{
	static constexpr array<int, 9> BIDS = { 80, 90, 100, 110, 120, 130, 140, 150, 160 };

public:
	Game<P>& game;
	
	Round ( Game<P>& g, PlayerId p, CardList&& deck );

};

template< class P = PolymorphicForwarderPlayer >
class Trick:
		public TrickInfo
{
public:
	Round<P>& round;
	
	Trick ( Round<P>& g, PlayerId p );

};

template< class P = PolymorphicForwarderPlayer >
class Turn:
		public TurnInfo
{
public:
	Trick<P>& trick;
	
	Turn ( Trick<P>& g, PlayerId p );

};

#include "game.impl.h"
