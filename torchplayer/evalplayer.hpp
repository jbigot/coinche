#pragma once

#include <torch/torch.h>

#include "game.hpp"
#include "random_player.hpp"

class EvalPlayer: public RandomPlayer
{
	PlayerId m_id;

	GameEngine m_test_game;

	torch::jit::Module m_evaluator;

	torch::Device m_dev;

public:
	EvalPlayer& evaluator(torch::jit::Module evaluator, torch::Device dev)
	{
		m_dev = dev;
		m_evaluator = evaluator.deepcopy();
		m_evaluator.eval();
		m_evaluator = torch::jit::optimize_for_inference(m_evaluator);
		m_evaluator.to(dev);
		return *this;
	}

	EvalPlayer(PlayerId id): RandomPlayer(id), m_id(id), m_dev("cpu") {}

	Card play_turn(GameRound const&, std::array<int, 4>, CardSet);
};
