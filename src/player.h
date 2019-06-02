#pragma once

#include "game_info.h"

class Player
{
public:
	void on_game_started () {}
	
	void on_auctions_started ( array<int, 2>, CardSet, PlayerId ) {}
	
	void on_bid_started ( Auction, PlayerId ) {}
	
	void on_bid_done ( Bid, Auction ) {}
	
	void on_auctions_done ( Auction ) {}
	
	void on_trick_started ( array<int, 2>, PlayerId ) {}
	
	void on_turn_started ( CardSet, array<int, 4>, CardList, PlayerId ) {}
	
	void on_turn_played ( CardSet, array<int, 4>, CardList ) {}
	
	void on_trick_played ( CardList, PlayerId, array<int, 2> ) {}
	
	void on_round_played ( array<CardList, 2>, array<int, 2>, int, array<int, 2> ) {}
	
	void on_game_played ( array<int, 2> ) {}
	
};
