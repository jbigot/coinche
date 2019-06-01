#pragma once

#include "game_info.h"

class Player
{
public:
	void on_game_started () {}
	
	void on_auctions_started ( PlayerId, CardSet ) {}
	
	void on_bid_started ( PlayerId ) {}
	
	void on_bid_done ( PlayerId, Bid, Auction ) {}
	
	void on_auctions_done ( Auction ) {}
	
	void on_trick_started ( CardSet, PlayerId ) {}
	
	void on_turn_started ( PlayerId ) {}
	
	void on_turn_played ( PlayerId, CardList ) {}
	
	void on_trick_played ( CardList, PlayerId, array<int, 2> ) {}
	
	void on_round_played ( array<CardList, 2>, array<int, 2>, int, array<int, 2> ) {}
	
	void on_game_played ( array<int, 2> ) {}
	
};
