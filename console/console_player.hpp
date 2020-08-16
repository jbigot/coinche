#pragma once

#include "card.hpp"
#include "game_info.hpp"
#include "player.hpp"

class ConsolePlayer: public Player
{
	void print_trick(CardList trick);

	std::vector<Card> select_in_hand(CardSet hand, CardSet playable);

	PlayerId m_id;

	Auction m_auction;

	PlayerId m_trick_starter;

  public:
	ConsolePlayer(PlayerId id): m_id(id)
	{}

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId);

	Bid do_bid(Auction);

	void on_auctions_done(Auction);

	void on_trick_started(std::array<int, 2>, PlayerId);

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, int,
			std::array<int, 2>);
};
