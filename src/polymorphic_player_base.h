#pragma once

#include "game_info.h"

class PolymorphicForwarderPlayer;

class PolymorphicPlayerBase
{
public:
	PolymorphicPlayerBase ( PolymorphicForwarderPlayer& );
	
	virtual ~PolymorphicPlayerBase() {}
	
	virtual void on_game_started ( const GameInfo& ) {}
	
	virtual void on_round_started ( const RoundInfo& ) {}
	
	virtual void on_bidding_started () {}
	
	virtual void on_bidding_ended () {}
	
	virtual void on_trick_started ( const TrickInfo& ) {}
	
	virtual void on_turn_started ( const TurnInfo& ) {}
	
	virtual Card play ( const TurnInfo& turn ) = 0;
	
	virtual void on_turn_ended ( const TurnInfo& ) {}
	
	virtual void on_trick_ended ( const TrickInfo& ) {}
	
	virtual void on_round_ended ( const RoundInfo& ) {}
	
	virtual void on_game_ended (const GameInfo&) {}
	
};
