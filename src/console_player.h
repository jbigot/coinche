#pragma once

#include "card.h"
#include "game_info.h"
#include "player.h"

using namespace std;

class ConsolePlayer:
		public Player
{
	void print_trick(CardList trick);
	
	vector<Card> select_in_hand( CardSet hand, CardSet playable );
	
	PlayerId m_id;
	
	Auction m_auction;

	PlayerId m_trick_starter;

public:
	ConsolePlayer ( PlayerId id ): m_id(id) {}
	
	void on_auctions_started ( PlayerId, CardSet );
	
	Bid do_bid(Auction);
	
	void on_auctions_done ( Auction );
	
	void on_trick_started ( CardSet, PlayerId );
	
	Card play_turn ( CardList, CardSet, CardSet );
	
	void on_trick_played ( CardList, PlayerId, array<int, 2> );
	
	void on_round_played ( array<CardList, 2>, array<int, 2>, int, array<int, 2> );
	
};
