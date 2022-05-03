#pragma once

#include <torch/torch.h>

#include "game.hpp"
#include "random_player.hpp"

class EvalPlayer: public RandomPlayer
{
protected:
	torch::jit::Module m_nn;

	GameEngine m_test_game;
	
public:
	EvalPlayer(PlayerId id, torch::jit::Module nn): RandomPlayer(id), m_nn(std::move(nn)) {}

	Card play_turn(GameRound const& , std::array<int, 4> , CardSet );
};

#include "game.cpp.hpp"

extern template class Game<EvalPlayer>;
