#pragma once

#include <torch/torch.h>

#include <game_info.hpp>

static constexpr int fact(int n)
{
	return n < 2 ? n : n * fact(n - 1);
}

static constexpr auto CARDS_PER_SUITE = 8;
static constexpr auto NB_SUITE = 4;
static constexpr auto NB_CARDS = NB_SUITE * CARDS_PER_SUITE;
static constexpr auto NB_TEAM = 2;
static constexpr auto NB_PLAYER = 2 * NB_TEAM;
// 82 90 100 110 120 130 140 150 160 170 180 250 270
static constexpr auto NB_CONTRACT = 13;

static constexpr auto SUITE_ARRANG = fact(NB_SUITE - 1);

class PlayNNImpl: public torch::nn::Module
{
public:
	/** Number of features with 1 bool per card:
	 * - cards in hand
	 * - cards won
	 * - card played
	 */
	static constexpr auto NB_DECK_FEATURES = 3;

	/** Number of simple 1 bit features:
	 * - belote
	 * - hand starter
	 * - 17 random features
	 */
	static constexpr auto NB_SINGLE_FEATURES = 19;

	/** Input features:
	 * - all features with 1 bool per card
	 * - selected contract: NB_CONTRACT
	 * - all simple 1 bit features
	 */
	static constexpr auto NB_INPUT_FEATURE = NB_DECK_FEATURES * NB_CARDS + NB_CONTRACT + NB_SINGLE_FEATURES;

	/** Output features:
	 * - contract realization
	 */
	static constexpr auto NB_OUTPUT_FEATURES = 1;

	PlayNNImpl();

	/**
	 *
	 * \param input a Tensor[NB_BATCH × NB_PLAYER × NB_INPUT_FEATURE]
	 * \return a Tensor[NB_BATCH × NB_OUTPUT]
	 */
	torch::Tensor forward(torch::Tensor input);

	static torch::Tensor tensorize(std::array<CardSet, 4> hands, std::array<Card, 4> played, std::array<CardSet, 2> won, Auction contract,
			PlayerId starter);

	double eval(std::array<CardSet, 4> hands, std::array<Card, 4> played, std::array<CardSet, 2> won, Auction contract,
			PlayerId starter);

private:
	torch::nn::Conv2d m_conv1;

	torch::nn::Conv2d m_conv2;

	torch::nn::Conv2d m_conv3;

	torch::nn::MaxPool1d m_team_max;

	torch::nn::Conv1d m_team1;

	torch::nn::Conv1d m_team2;

	torch::nn::Conv1d m_team3;

	torch::nn::Linear m_full1;

	torch::nn::Linear m_full2;

	torch::nn::Linear m_full3;
};

TORCH_MODULE(PlayNN);

