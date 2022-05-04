#pragma once

#include <torch/torch.h>

#include "game.hpp"
#include "hands_storing.hpp"

class EvalPlayer: public HandsStoring
{
protected:
	GameEngine m_test_game;

public:
	torch::jit::Module m_evaluator;

	EvalPlayer(PlayerId id): HandsStoring(id) {}

	Card play_turn(GameRound const&, std::array<int, 4>, CardSet);
};

#include "game.cpp.hpp"

extern template class Game<EvalPlayer>;
