#pragma once

#include <torch/torch.h>

#include "player.hpp"

class HandsStoreTrait: public Player
{
	struct OpenInfo
	{
		Auction contract;

		std::array<CardSet, 4> hands;

		std::array<Card, 4> played_cards;

		std::array<int, 2> round_score;

		PlayerId round_starter;

		torch::Tensor round_batch;

		std::vector<torch::Tensor> hands_batch;

		std::vector<torch::Tensor> targets_batch;
	};

public:
	HandsStoreTrait(PlayerId);

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId);

	void on_auctions_done(Auction);

	void on_trick_started(std::array<int, 2>, PlayerId);
	
	void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team, std::array<int, 2>);

	void on_game_played(std::array<int, 2>);
};

