#pragma once

#include <random>

#include "game_info.hpp"
#include "hand_sharing.hpp"
#include "random_player.hpp"
#include "range.hpp"

class MonteCarloPlayer: public HandSharing
{
protected:
	Auction m_auction;

	RandomPlayer m_bidder;

	array<int, 2> m_round_score;

	Game<RandomPlayer> m_test_game;

public:
	MonteCarloPlayer(PlayerId id, std::array<CardSet, 4>& shared_hands): HandSharing(id, shared_hands), m_bidder(id)
	{}

	void on_auctions_started(std::array<int, 2> score, CardSet hand, PlayerId id)
	{
		m_bidder.on_auctions_started(score, hand, id);
	}
	void on_auctions_done(Auction auction) { m_auction = auction; }

	void on_trick_started(std::array<int, 2> round_score, PlayerId) { m_round_score = round_score; }

	Bid do_bid(Auction auction) { return m_bidder.do_bid(auction); }

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet playable);
};
