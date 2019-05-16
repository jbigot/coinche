#pragma once

#include "game_info.h"

class PlayerBase
{
public:
	void on_game_started ( const GameInfo& ) {}
	
	void on_round_started ( const RoundInfo& ) {}
	
	void on_bidding_started () {}
	
	void on_bidding_ended () {}
	
	void on_trick_started ( const TrickInfo& ) {}
	
	void on_turn_started(const TurnInfo& ) {}
	
	void on_turn_ended ( const TurnInfo& ) {}
	
	void on_trick_ended ( const TrickInfo& ) {}
	
	void on_round_ended ( const RoundInfo& ) {}
	
	void on_game_ended (const GameInfo&) {}
	
};
