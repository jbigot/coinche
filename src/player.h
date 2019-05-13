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
	
	virtual void on_round_started () {}
	
	virtual void on_round_cardplay () {}
	
	virtual void on_trick_started () {}
	
	virtual void on_turn_started () {}
	
	virtual void on_turn_ended () {}
	
	virtual void on_trick_collection () {}
	
	virtual void on_trick_ended () {}
	
	virtual void on_round_ended () {}
	
};
