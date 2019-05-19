#pragma once

#include "game_info.h"
#include "polymorphic_player_base.h"

class PolymorphicForwarderPlayer
{
private:
	friend class PolymorphicPlayerBase;
	
	PolymorphicPlayerBase* m_p = nullptr;
	
public:
	const PlayerId id;
	
	PolymorphicForwarderPlayer ( PlayerId i ): id(i) {}
	
	void on_game_started ( const GameInfo& game ) { m_p->on_game_started(game); }
	
	void on_round_started ( const RoundInfo& round ) { m_p->on_round_started(round); }
	
	void on_bidding_started () { m_p->on_bidding_started(); }
	
	void on_bidding_ended () { m_p->on_bidding_ended(); }
	
	void on_trick_started ( const TrickInfo& trick ) { m_p->on_trick_started(trick); }
	
	void on_turn_started ( const TurnInfo& turn ) { m_p->on_turn_started(turn); }
	
	Card play( const TurnInfo& t ) { return m_p->play(t); }
	
	void on_turn_ended ( const TurnInfo& turn ) { m_p->on_turn_ended(turn); }
	
	void on_trick_ended ( const TrickInfo& trick ) { m_p->on_trick_ended(trick); }
	
	void on_round_ended ( const RoundInfo& round ) { m_p->on_round_ended(round); }
	
	void on_game_ended (const GameInfo& game ) { m_p->on_game_ended(game); }
	
};
