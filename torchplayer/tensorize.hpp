#pragma once

#include <iostream>

#include <torch/torch.h>

#include <game_info.hpp>

namespace {

static consteval int fact(int n)
{
	return n < 2 ? n : n * fact(n - 1);
}

static constexpr auto SUITE_ARRANG = fact(Card::SUITS.size() - 1);

static inline uint8_t card_id(Card card, Suit trump, int arrangement = 0)
{
	static constexpr int SHIFT[SUITE_ARRANG][Card::SUITS.size() - 1] =
			{{1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1}, {3, 1, 2}, {3, 2, 1}};
	uint8_t result = card.value().id();
	if (card.suit().id() < trump.id()) {
		result += SHIFT[arrangement][(card.suit().id()) >> 3] << 3;
	} else if (card.suit().id() > trump.id()) {
		result += SHIFT[arrangement][((card.suit().id()) >> 3) - 1] << 3;
	}
	return result;
}

/**
 * @param tensor a Tensor[NB_CARDS]
 */
static inline void add_to_tensor(torch::Tensor tensor, Suit trump, Card card)
{
	tensor[card_id(card, trump)] = 1.;
}

/**
 * @param tensor a Tensor[NB_CARDS]
 */
static inline void add_to_tensor(torch::Tensor tensor, Suit trump, CardSet cards)
{
	for (auto card: cards) {
		add_to_tensor(tensor, trump, card);
	}
}

/**
 * @param tensor a Tensor[NB_CARDS]
 */
static inline void add_to_tensor(torch::Tensor tensor, Suit trump, CardList cards)
{
	for (auto card: cards) {
		add_to_tensor(tensor, trump, card);
	}
}

} // namespace
