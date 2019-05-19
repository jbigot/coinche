#pragma once

#include <array>

#include "card.h"

using namespace std;

enum PlayerId { SOUTH, EAST, NORTH, WEST };

struct GameInfo
{
	// game_start -> game_end
	
	array<int, 2> score = {0, 0};
	
};

struct RoundInfo
{
	// round_start -> round_end
	
	const PlayerId starter;
	
	array<CardSet, 4> hands;
	
	// bidding_end -> round_end
	
	/*const*/ PlayerId taker;
	
	/*const*/ Suit trump = Card::HEARTS;
	
	/*const*/ int bid;
	
	array<CardList, 2> tricks;
	
	array<int, 2> score = {0, 0};
	
	// round_end
	
	int winner;
	
	RoundInfo ( PlayerId s ): starter(s), taker(s) {}
	
};

struct TrickInfo
{
	// trick_start -> trick_end
	
	const PlayerId starter;
	
	CardList cards;
	
	// trick_end
	
	/*const*/ PlayerId winner;
	
	TrickInfo ( PlayerId s ): starter(s), winner(s) {}
	
};

struct TurnInfo
{
	// turn_start -> turn_end
	
	const PlayerId player;
	
	/*const*/ CardSet playable;
	
	// turn_end
	
	Card played;
	
	TurnInfo ( PlayerId p ): player(p) {}
	
};
