#pragma once

#include "card.h"
#include "game_info.h"
#include "player_base.h"

using namespace std;

class ConsolePlayer:
		public PlayerBase
{
	void print_center();
	
	vector<Card> select_in_hand( const TurnInfo& turn );
	
	PlayerId m_id;
	
	const RoundInfo* m_round;
	
	const TrickInfo* m_trick;
	
public:
	ConsolePlayer ( PlayerId id ): m_id(id) {}
	
	void on_round_started(const RoundInfo & );
	
	void on_bidding_ended();
	
	void on_trick_started(const TrickInfo & );
	
	Card play( const TurnInfo& turn );
	
	void on_trick_ended(const TrickInfo & );
	
	void on_round_ended(const RoundInfo & );
	
};
