#pragma once

#include <algorithm>

#include "player.hpp"

class HandCounting: public Player
{
	PlayerId m_id;

public:
	std::array<unsigned long, 32> nb_playable_by_turn;

	HandCounting(PlayerId id): Player(id), m_id(id) { reset(); }

	void reset() { nb_playable_by_turn = {0}; }

	void on_your_turn_started(GameRound const& state, std::array<int, 4>, CardSet)
	{
		auto turn = 8 - state.hands()[m_id.id()].size();
		nb_playable_by_turn[turn * 4 + state.trick().size()] += state.trick().size();
	}
};
