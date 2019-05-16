#pragma once

#include <chrono>

#include "random_player.h"

using namespace std;

class PrintingRandomPlayer:
	public RandomPlayer
{
	static constexpr std::array<const char*,4> NAMES = { "SOUTH", " EAST", "NORTH", " WEST" };

	static constexpr int PRINT_PERIOD = 1;

	int m_round_played;

	chrono::high_resolution_clock::time_point m_start;

	const GameInfo* m_game;

	const RoundInfo* m_round;

public:
	PrintingRandomPlayer(PlayerId id);

	void on_game_started(const GameInfo& game);

	void on_round_started(const RoundInfo& round);

	void on_bidding_ended();

	void on_trick_ended(const TrickInfo& trick);

	void on_round_ended(const RoundInfo& round);

	void on_game_ended (const GameInfo&);

};
