#pragma once

#include "card.h"

using namespace std;

class Hand;

class Game;

class Player
{
	Hand& m_hand;
	
protected:
	Player ( Hand& hand );
	
	Hand& hand () { return m_hand; }
	
	Game& game ();
	
public:
	virtual ~Player ();
	
	virtual void on_round_dealt ( int rank ) {}
	
	virtual void on_round_started ( Suit ) {}
	
	virtual void on_turn_started () {}
	
	virtual void on_card_played () {}
	
	virtual void on_trick_closed ( int winner ) {}
	
};
