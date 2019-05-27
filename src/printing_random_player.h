#pragma once

#include "random_player.h"

using namespace std;

class PrintingRandomPlayer:
	public RandomPlayer
{
	static constexpr std::array<const char*,4> NAMES = { "SOUTH", " EAST", "NORTH", " WEST" };

	static constexpr int PRINT_PERIOD = 1;

	PlayerId m_trick_starter;

public:
	PrintingRandomPlayer ( PlayerId id );

	void on_auctions_done ( Auction );
	
	void on_trick_started ( CardSet, PlayerId );

	void on_trick_played ( CardList, PlayerId, array<int, 2> );

	void on_round_played ( array<CardList, 2>, array<int, 2>, int, array<int, 2> );

	void on_game_played ( array<int, 2> );

};
