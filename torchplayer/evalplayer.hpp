#pragma once

#include <torch/torch.h>

#include "game.hpp"
#include "random_player.hpp"

class EvalPlayer: public RandomPlayer
{
	PlayerId m_id;

protected:
	GameEngine m_test_game;

public:
	torch::jit::Module m_evaluator;

	EvalPlayer(PlayerId id): RandomPlayer(id), m_id(id) {}

	Card play_turn(GameRound const&, std::array<int, 4>, CardSet);
};
