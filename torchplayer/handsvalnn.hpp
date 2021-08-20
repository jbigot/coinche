#pragma once

#include <torch/torch.h>

#include <game_info.hpp>

static constexpr int fact(int n)
{
	return n < 2 ? n : n * fact(n - 1);
}

static constexpr auto NB_CARDS = Card::SUITS.size() * Card::VALUES.size();

static constexpr auto SUITE_ARRANG = fact(Card::SUITS.size() - 1);

class HandsvalNNImpl: public torch::nn::SequentialImpl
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

	HandsvalNNImpl();

	/** Predicts the number of points the starting player team will make
	 * - the players are ordered with the hand starter first
	 * - all players hold the same number of cards
	 *
	 * \return a prediction for the number of points the starting player team will make
	 */
	double eval(Suit trump, std::array<CardSet, 4> hands, CardList trick, PlayerId trick_starter);

	static torch::Tensor tensorize(Suit trump, std::array<CardSet, 4> hands, CardList trick, PlayerId trick_starter);

};

TORCH_MODULE(HandsvalNN);

