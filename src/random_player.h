#pragma once

#include <random>

#include "card.h"
#include "game_info.h"
#include "player_base.h"

using namespace std;

class RandomPlayer:
		public PlayerBase
{
	mt19937_64 m_rand{(random_device())()};

public:
	RandomPlayer ( PlayerId ) {}
	
	Card play ( const TurnInfo& turn )
	{
		int choice = uniform_int_distribution<int>(0, turn.playable.size()-1)(m_rand);
		return turn.playable[choice];
	}
	
};
