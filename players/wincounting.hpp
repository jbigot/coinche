#pragma once

#include <algorithm>

#include "player.hpp"

class WinCounting: public Player
{
	PlayerId m_id;

	long m_rounds_played;

	long m_rounds_won;

public:
	long rounds_played() const { return m_rounds_played; }

	long rounds_won() const { return m_rounds_won; }

	std::array<unsigned long, 32> nb_playable_by_turn;

	WinCounting(PlayerId id): Player(id), m_id(id) { reset(); }

	void reset()
	{
		m_rounds_played = 0;
		m_rounds_won = 0;
	}

	void on_game_started() { reset(); }

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team winner,
			std::array<int, 2>)
	{
		++m_rounds_played;
		if (winner == m_id.team()) {
			++m_rounds_won;
		}
	}
};
