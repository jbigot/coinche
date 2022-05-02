#pragma once

#include <random>

#include "game_info.hpp"
#include "player.hpp"
#include "range.hpp"

class RandomPlayer: public Player
{
protected:
	std::mt19937_64 m_rand{(std::random_device())()};

	Bid m_bid;

public:
	RandomPlayer(PlayerId id): Player(id) {}

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId)
	{
		static std::uniform_int_distribution suiter(0, 3);
		static std::discrete_distribution<uint8_t>
				bidder{51000, 15500, 15800, 10000, 5000, 1950, 593, 141, 26, 1, 1, 1, 1, 1};
		m_bid = {bidder(m_rand), Card::SUITS[suiter(m_rand)]};
	}

	Bid do_bid(Contract) { return m_bid; }

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet playable)
	{
		int choice = std::uniform_int_distribution<int>(0, playable.size() - 1)(m_rand);
		auto selected = playable.begin();
		for ([[maybe_unused]] auto const _: view::iota(0, choice)) {
			++selected;
		}
		return *selected;
	}
};

#include "game.cpp.hpp"

extern template class Game<RandomPlayer>;
