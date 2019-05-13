#pragma once

#include "player.h"

using namespace std;

class ConsolePlayer:
		public Player
{
	void print_center();
	
	vector<Card> print_hand();
	
public:
	ConsolePlayer ( Hand& hand );
	
	void on_round_started ( Suit trump ) override;
	
	void on_turn_started() override;
	
	void on_trick_closed(int winner) override;
	
};
