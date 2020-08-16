#pragma once

#include "random_player.hpp"

class PrintingRandomPlayer: public RandomPlayer
{
	static constexpr std::array<const char*, 4> NAMES = {
			"SOUTH", " EAST", "NORTH", " WEST"};

	static constexpr int PRINT_PERIOD = 1;

	PlayerId m_trick_starter;

  public:
	PrintingRandomPlayer(PlayerId id);

	void on_auctions_done(Auction);

	void on_trick_started(std::array<int, 2>, PlayerId);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, int,
			std::array<int, 2>);

	void on_game_played(std::array<int, 2>);
};
