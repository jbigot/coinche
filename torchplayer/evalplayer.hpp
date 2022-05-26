#pragma once

#include <torch/torch.h>

#include "game.hpp"
#include "hands_storing.hpp"
#include "random_player.hpp"

class EvalPlayer: public RandomPlayer
{
	PlayerId m_id;

	GameEngine m_test_game;

	torch::jit::Module m_evaluator;

	torch::Device m_dev;
	torch::Device m_cpu;

	torch::Tensor m_tensor;
	torch::Tensor m_coefs;
	torch::Tensor m_expectations;

public:
	EvalPlayer& evaluator(torch::jit::Module evaluator, torch::Device dev)
	{
		m_dev = dev;
		m_evaluator = evaluator.deepcopy();
		return *this;
	}

	EvalPlayer(PlayerId id)
			: RandomPlayer(id)
			, m_id(id)
			, m_dev(torch::Device("cpu"))
			, m_cpu(torch::Device("cpu"))
			, m_tensor(torch::empty({8, HandsStoring::NB_CARDSETS, NB_CARDS},
					  torch::TensorOptions().dtype(torch::kFloat32)))
			, m_coefs(torch::empty({8}, torch::TensorOptions().dtype(torch::kFloat32)))
	{}

	Card play_turn(GameRound const&, std::array<int, 4>, CardSet);
};
