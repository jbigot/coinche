#pragma once

#include <chrono>
#include <iostream>

#include "game_info.hpp"
#include "player.hpp"

class FrequencyCounting: public Player
{
protected:
	int m_round_played = 0;

	std::chrono::high_resolution_clock::time_point m_start;

public:
	FrequencyCounting(PlayerId id): Player(id) {}

	void on_game_started() { m_start = std::chrono::high_resolution_clock::now(); }

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId) { ++m_round_played; }

	void on_game_played(std::array<int, 2>)
	{
		using namespace std;
		using namespace std::chrono;
		cout << "Freq:  "
			 << (m_round_played
						/ duration_cast<duration<double, ratio<1>>>(high_resolution_clock::now() - m_start).count())
			 << " games/s" << endl;
	}
};
