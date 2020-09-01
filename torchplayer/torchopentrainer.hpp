#pragma once

#include <memory>
#include <random>

#include <torch/torch.h>

#include "player.hpp"
#include "playnn.hpp"

class TorchOpenTrainer: public PlayerId
{
public:
	struct OpenInfo
	{
		PlayNN net;

		std::array<CardSet, 4> hand;

		std::array<Card, 4> played;

		std::array<CardSet, 2> won;

		Auction contract;

		PlayerId starter;

		torch::Tensor hands_batch;

		torch::data::Example<> batch;
	};

private:
	std::mt19937_64 m_rand{(std::random_device())()};

	PlayerId m_id;

	PlayerId m_trick_starter;

	int m_round_played = 0;

	OpenInfo& m_info;

public:
	TorchOpenTrainer(PlayerId, OpenInfo&);

	void on_game_started();

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId);

	void on_bid_started(Auction, PlayerId);

	Bid do_bid(Auction);

	void on_bid_done(Bid, Auction);

	void on_auctions_done(Auction);

	void on_trick_started(std::array<int, 2>, PlayerId);

	void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId);

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet playable);

	void on_turn_played(CardSet, std::array<int, 4>, CardList);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team, std::array<int, 2>);

	void on_game_played(std::array<int, 2>);
};
