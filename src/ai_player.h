#pragma once

#include <random>

#include "card.h"
#include "game_info.h"
#include "player_base.h"

using namespace std;

class AiPlayer:
		public PlayerBase
{
	mt19937_64 m_rand{(random_device())()};

	PlayerId m_id;

	array<array<float, 32>, 4> m_hands_proba;

	array<CardSet, 4> m_played;

public:
	AiPlayer ( PlayerId );
	
	void on_round_started(const RoundInfo&);
	
	void on_turn_ended(const TurnInfo&);
	
	Card play (const TurnInfo&);
	
};

