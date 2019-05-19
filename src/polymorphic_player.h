#pragma once

#include "game_info.h"
#include "polymorphic_player_base.h"
#include "polymorphic_forwarder_player.h"

template<class P>
class PolymorphicPlayer:
		PolymorphicPlayerBase
{
private:
	P m_p;
	
public:
	PolymorphicPlayer ( PolymorphicForwarderPlayer& w ): PolymorphicPlayerBase(w), m_p(w.id) {}
	
	void on_game_started ( const GameInfo& game ) override { m_p.on_game_started(game); }
	
	void on_round_started ( const RoundInfo& round ) override { m_p.on_round_started(round); }
	
	void on_bidding_started () override { m_p.on_bidding_started(); }
	
	void on_bidding_ended () override { m_p.on_bidding_ended(); }
	
	void on_trick_started ( const TrickInfo& trick ) override { m_p.on_trick_started(trick); }
	
	void on_turn_started ( const TurnInfo& turn ) override { m_p.on_turn_started(turn); }
	
	Card play( const TurnInfo& turn ) override { return m_p.play(turn); }
	
	void on_turn_ended ( const TurnInfo& turn ) override { m_p.on_turn_ended(turn); }
	
	void on_trick_ended ( const TrickInfo& trick ) override { m_p.on_trick_ended(trick); }
	
	void on_round_ended ( const RoundInfo& round ) override { m_p.on_round_ended(round); }
	
	void on_game_ended (const GameInfo& game ) override { m_p.on_game_ended(game); }
	
};

