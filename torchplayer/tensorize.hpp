#pragma once

#include <iostream>

#include <torch/torch.h>

#include <game_info.hpp>

namespace {

template <class T, class U>
concept same = std::is_same_v<T, U>;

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
	tensor[card_id(card, trump)] = 1;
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

/**
 * @param tensor a Tensor[NB_CARDSETS][NB_CARDS]
 */
template <class T>
requires same<T, torch::Tensor>
static inline auto operator+=(T&& tensor, GameRound const& state)
{
	static constexpr int MAX_CARDS_PLAYED = PlayerId::ALL.size() - 1;

	for (auto pp: views::iota(0u, PlayerId::ALL.size())) {
		auto player = state.player() + pp;
		add_to_tensor(tensor.index({static_cast<int>(pp)}),
				state.contract().trump,
				state.hands()[player.id()]);
	}
	int constexpr trick_start = PlayerId::ALL.size();
	int const shft = MAX_CARDS_PLAYED - state.trick().size();
	for (auto tt: views::iota(0, static_cast<int>(state.trick().size()))) {
		add_to_tensor(tensor.index({trick_start + tt + shft}),
				state.contract().trump,
				state.trick()[tt]);
	}
	int constexpr gains_start = trick_start + MAX_CARDS_PLAYED;
	for (auto tt: views::iota(0, static_cast<int>(Team::ALL.size()))) {
		auto const team = state.player().team() + tt;
		add_to_tensor(tensor.index({gains_start + tt}),
				state.contract().trump,
				state.tricks()[team.id()]);
	}
	return std::forward<T>(tensor);
}

} // namespace
