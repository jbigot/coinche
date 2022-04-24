#pragma once

#include <torch/torch.h>

#include "game_info.hpp"
#include "random_player.hpp"

class HandsStoring
		: public RandomPlayer
		, public OpenPlayerBase
{
	static constexpr int NB_ROUNDS = 32;
    
	static constexpr int NB_PLAYER_HANDS = PlayerId::ALL.size();
    
	static constexpr int MAX_CARDS_PLAYED = PlayerId::ALL.size() - 1;
    
	static constexpr int NB_CARDSETS = PlayerId::ALL.size() + MAX_CARDS_PLAYED + Team::ALL.size();

	/// a Tensor[NB_ROUNDS][NB_CARDS × NB_CARDSETS]
	torch::Tensor m_hand_batch;

	int m_turn_id;

public:
	HandsStoring(PlayerId id): RandomPlayer(id), OpenPlayerBase(id) {}

	void on_auctions_done(Contract);

	Card play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable);
    
};
