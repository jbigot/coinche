#pragma once

#include <array>

#include "card.h"

using namespace std;

enum PlayerId { SOUTH, EAST, NORTH, WEST };

struct GameInfo
{
	array<int, 2> score = {0, 0};
	
};

struct RoundInfo
{
	PlayerId starter;
	
	array<CardSet, 4> hands;
	
	PlayerId taker;
	
	Suit trump = Card::HEARTS;
	
	int bid;
	
	array<CardList, 2> tricks;
	
	array<int, 2> score = {0, 0};
	
	int winner;
	
	RoundInfo ( PlayerId s ): starter(s), taker(s) {}
	
};

struct TrickInfo
{
	PlayerId starter;
	
	PlayerId winner;
	
	CardList cards;
	
	TrickInfo ( PlayerId s ): starter(s), winner(s) {}
	
};

struct TurnInfo
{
	PlayerId player;
	
	CardSet playable;
	
	TurnInfo ( PlayerId p ): player(p) {}
	
};

