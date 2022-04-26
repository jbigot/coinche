#pragma once

#include <algorithm>

#include "player.hpp"

class HandCounting: public Player
{
public:
	std::array<unsigned long, 32> nb_playable_by_turn;

	HandCounting(PlayerId id): Player(id) { reset(); }

	void reset() { nb_playable_by_turn = {0}; }

	void on_your_turn_started(CardSet hand, std::array<int, 4>, CardList played, CardSet playable)
	{
		auto turn = 8 - hand.size();
		nb_playable_by_turn[turn * 4 + played.size()] += playable.size();
	}
};
