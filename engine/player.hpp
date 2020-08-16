#pragma once

#include "game_info.hpp"

class Player
{
  public:
	void on_game_started()
	{}

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId)
	{}

	void on_bid_started(Auction, PlayerId)
	{}

	void on_bid_done(Bid, Auction)
	{}

	void on_auctions_done(Auction)
	{}

	void on_trick_started(std::array<int, 2>, PlayerId)
	{}

	void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId)
	{}

	void on_turn_played(CardSet, std::array<int, 4>, CardList)
	{}

	void on_trick_played(CardList, PlayerId, std::array<int, 2>)
	{}

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, int,
			std::array<int, 2>)
	{}

	void on_game_played(std::array<int, 2>)
	{}
};
