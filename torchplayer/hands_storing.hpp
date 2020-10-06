#pragma once

#include <torch/torch.h>

#include "hand_sharing.hpp"

class HandsStoring: public HandSharing
{

	torch::Tensor& m_hand_batch;

public:
	HandsStoring(PlayerId);

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId);

	void on_auctions_done(Auction);

	void on_trick_started(std::array<int, 2>, PlayerId);
	
	void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team, std::array<int, 2>);

	void on_game_played(std::array<int, 2>);
};

