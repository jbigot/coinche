#pragma once

#include <torch/torch.h>

#include <game_info.hpp>

static constexpr int fact(int n)
{
	return n < 2 ? n : n * fact(n - 1);
}

static constexpr auto NB_CARDS = Card::SUITS.size() * Card::VALUES.size();
// static constexpr auto NB_TEAM = Team::ALL.size();
// static constexpr auto NB_PLAYER = PlayerId::ALL.size();

static constexpr auto SUITE_ARRANG = fact(Card::SUITS.size() - 1);

class PlayNNImpl: public torch::nn::Module
{
public:
	/** Number of features with 1 bool per card:
	 * - cards in hand
	 * - card played
	 */
	static constexpr auto NB_DECK_FEATURES = 1;

	/** Number of simple 1 bit features:
	 * - points to make
	 * - hand starter
	 * - 6 random features
	 */
	static constexpr auto NB_SINGLE_FEATURES = 8;

	/** Input features:
	 * - all features with 1 bool per card
	 * - all simple 1 bit features
	 */
	static constexpr auto NB_INPUT_FEATURE = NB_DECK_FEATURES * NB_CARDS + NB_SINGLE_FEATURES;

	/** Output features:
	 * - contract realization
	 */
	static constexpr auto NB_OUTPUT_FEATURES = 1;

	PlayNNImpl();

	/** Evaluates the probability of making a minimum number of points
	 * - the players are ordered with the hand starter first
	 * - at maximum 3 cards can be in played status (one for each of the first 3 players)
	 *
	 * \param input a Tensor[NB_BATCH × NB_PLAYER × NB_INPUT_FEATURE] the players are ordered as 
	 * \return a Tensor[NB_BATCH × NB_OUTPUT]
	 */
	torch::Tensor forward(torch::Tensor input);

	static torch::Tensor tensorize(std::array<CardSet, 4> hands, std::array<Card, 4> played, std::array<CardSet, 2> won,
			Auction contract, PlayerId starter);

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
