#pragma once

#include <algorithm>

#include "player.hpp"

class HandCounting: public Player
{
public:
	std::array<unsigned long, 8> nb_playable_by_turn;

	HandCounting(PlayerId id): Player(id) { reset(); }

	void reset() { nb_playable_by_turn = {0}; }

	void on_your_turn_started(CardSet, std::array<int, 4> hands_size, CardList, CardSet playable)
	{
		auto turn = 8 - *std::max_element(hands_size.begin(), hands_size.end());
		nb_playable_by_turn[turn] += playable.size();
	}
};
