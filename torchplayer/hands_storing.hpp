#pragma once

#include <torch/torch.h>

#include "game_info.hpp"
#include "random_player.hpp"

class HandsStoring
		: public RandomPlayer
		, public OpenPlayerBase
{
public:
	static constexpr int MAX_CARDS_PLAYED = PlayerId::ALL.size() - 1;

	static constexpr int NB_CARDSETS = PlayerId::ALL.size() + MAX_CARDS_PLAYED + Team::ALL.size();

private:
	PlayerId m_id;

	int m_round_id = 0;

	int m_trick_id;

	/// a Tensor[NB_TRICKS][NB_CARDSETS][NB_CARDS]
	torch::Tensor m_round_hands;

	/// a Tensor[NB_TRICKS][NB_TEAMS]
	torch::Tensor m_round_expectations;

public:
	/// a Tensor[NB_ROUNDS][NB_TRICKS][NB_CARDSETS][NB_CARDS]
	torch::Tensor m_hand_batches;

	/// a Tensor[NB_ROUNDS][NB_TRICKS][NB_TEAMS]
	torch::Tensor m_expectation_batches;

	HandsStoring(PlayerId id): RandomPlayer(id), OpenPlayerBase(id), m_id(id) {}

	void on_game_started() { m_round_id = 0; }

	void on_auctions_done(Contract);

	Card play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team, std::array<int, 2>);
};

extern template class Game<HandsStoring>;
