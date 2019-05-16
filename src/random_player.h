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

	const TurnInfo* m_turn;

public:
	RandomPlayer ( PlayerId ) {}
	
	void on_turn_started(const TurnInfo& turn) { m_turn = &turn; }
	
	Card play ()
	{
		return m_turn->playable[uniform_int_distribution<int>(0, m_turn->playable.size())(m_rand)];
	}
	
};
