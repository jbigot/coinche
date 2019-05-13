#pragma once

#include "player.h"

using namespace std;

class ConsolePlayer:
		public Player
{
	void print_center();
	
	vector<Card> print_hand();
	
public:
	ConsolePlayer ( Hand& hand ): Player(hand) {}
	
	void on_round_started() override;
	
	void on_round_cardplay () override;
	
	void on_turn_started () override;
	
	void on_trick_ended () override;
	
	void on_round_ended () override;
	
	
	
};
