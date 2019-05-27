#pragma once

#include <array>

#include "card.h"

using namespace std;

enum PlayerId: uint8_t { SOUTH, EAST, NORTH, WEST };

struct Bid
{
	static constexpr array<int, 14> VALUES = { 0, 80, 90, 100, 110, 120, 130, 140, 150, 160, 170, 180, 250, 270 };
	
	uint8_t value;
	
	Suit trump;
	
};

struct Auction:
		Bid
{
	PlayerId taker;

};

struct RoundResult
{
	array<CardList, 2> tricks;

	array<int, 2> score = {0, 0};

	int winner;

};

struct TrickInfo
{
	CardList cards;
	
	PlayerId winner;
	
};
