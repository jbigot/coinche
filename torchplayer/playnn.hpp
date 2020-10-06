#pragma once

#include <torch/torch.h>

#include <game_info.hpp>

static constexpr int fact(int n)
{
	return n < 2 ? n : n * fact(n - 1);
}

static constexpr auto NB_CARDS = Card::SUITS.size() * Card::VALUES.size();

static constexpr auto SUITE_ARRANG = fact(Card::SUITS.size() - 1);

class PlayNNImpl: public torch::nn::SequentialImpl
{
public:
	/** Number of features with 1 bool per card:
	 * - cards in hand
	 * - card played
	 */
	static constexpr auto NB_DECK_FEATURES = 2;

	/** Number of simple 1 bit features:
	 * - is next player
	 */
	static constexpr auto NB_SINGLE_FEATURES = 1;

	/** Input features:
	 * - all features with 1 bool per card
	 * - all simple 1 bit features
	 */
	static constexpr auto NB_INPUT_FEATURE = NB_DECK_FEATURES * NB_CARDS + NB_SINGLE_FEATURES;

	/** Output features:
	 * - number of points to expect
	 */
	static constexpr auto NB_OUTPUT_FEATURES = 1;

	PlayNNImpl();

	/** Evaluates the probability of making a minimum number of points
	 * - the players are ordered with the hand starter first
	 * - at maximum 3 cards can be in played status (one for each of the first 3 players)
	 *
	 * \param input a
	 * [NB_BATCH × NB_INPUT_FEATURE × PlayerId::ALL.size() × SUITE_ARRANG]
	 * Tensor[NB_BATCH × NB_PLAYER × NB_INPUT_FEATURE] the players are ordered as
	 * \return a Tensor[NB_BATCH × NB_OUTPUT]
	 */
	// 	torch::Tensor forward(torch::Tensor input);

	static torch::Tensor tensorize(Suit trump, std::array<CardSet, 4> hands, CardList trick, PlayerId trick_starter);

	double eval(Suit trump, std::array<CardSet, 4> hands, CardList trick, PlayerId trick_starter);
};

TORCH_MODULE(PlayNN);
