#pragma once

#include <random>

#include "player.h"

using namespace std;

class RandomPlayer:
		public Player
{
	mt19937 m_rand;
	
public:
	RandomPlayer ( Hand& hand );
	
	void on_turn_started () override;
	
};
