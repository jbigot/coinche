#pragma once

#include <chrono>
#include <random>

#include "card.hpp"
#include "game_info.hpp"
#include "player.hpp"
#include "range.hpp"

class RandomPlayer: public Player
{
protected:
	std::mt19937_64 m_rand{(std::random_device())()};

	int m_round_played = 0;

	std::chrono::high_resolution_clock::time_point m_start;

	Bid m_bid;

public:
	RandomPlayer(PlayerId)
	{}

	void on_game_started()
	{
		m_start = std::chrono::high_resolution_clock::now();
	}

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId)
	{
		++m_round_played;
		static std::uniform_int_distribution suiter(0, 3);
		static std::discrete_distribution<uint8_t> bidder{510, 155, 158, 100,
				50.0, 19.5, 5.93, 1.41, 0.264, 0.01, 0.01, 0.01, 0.01, 0.01};
		m_bid = {bidder(m_rand), Card::SUITS[suiter(m_rand)]};
	}

	Bid do_bid(Auction)
	{
		return m_bid;
	}

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet playable)
	{
		int choice = std::uniform_int_distribution<int>(0, playable.size() - 1)(
				m_rand);
		auto selected = playable.begin();
		for ( auto ii: view::iota(0, choice) ) ++selected;
		return *selected;
	}

	void on_game_played(std::array<int, 2>)
	{
		std::cout << "Freq:  "
				  << (m_round_played
							 / std::chrono::duration_cast<std::chrono::duration<
									   double, std::ratio<1>>>(
									 std::chrono::high_resolution_clock::now()
									 - m_start)
									   .count())
				  << " games/s" << std::endl;
	}
};
