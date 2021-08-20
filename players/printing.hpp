#pragma once

#include "player.hpp"

class Printing: public Player
{
	static constexpr int PRINT_PERIOD = 1;

	void print_trick(CardList);

	PlayerId m_id;

	Contract m_auction;

	PlayerId m_trick_starter;

	int m_round_played = 0;

public:
	Printing(PlayerId);

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId);

	void on_auctions_done(Contract);

	void on_trick_started(std::array<int, 2>, PlayerId);

	void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team, std::array<int, 2>);

	void on_game_played(std::array<int, 2>);
};
