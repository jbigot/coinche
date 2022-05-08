#pragma once

#include <torch/torch.h>

#include "game.hpp"
#include "random_player.hpp"

class EvalPlayer: public RandomPlayer
{
	PlayerId m_id;

protected:
	GameEngine m_test_game;

	long m_;

	long& m_rounds_played;

	long& m_rounds_won;

public:
	torch::jit::Module m_evaluator;

	EvalPlayer(PlayerId id, long& rounds_played, long& rounds_won)
			: RandomPlayer(id)
			, m_id(id)
			, m_rounds_played(rounds_played)
			, m_rounds_won(rounds_won)
	{}

	EvalPlayer(PlayerId id)
			: RandomPlayer(id)
			, m_id(id)
			, m_(0)
			, m_rounds_played(m_)
			, m_rounds_won(m_)
	{}

	Card play_turn(GameRound const&, std::array<int, 4>, CardSet);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team, std::array<int, 2>);
};

extern template class Game<EvalPlayer>;
