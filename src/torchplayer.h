#pragma once

#include <chrono>
#include <random>

#include <torch/torch.h>

#include "card.h"
#include "game_info.h"
#include "player.h"

using namespace std;
using namespace std::chrono;
using namespace torch;

class RandomPlayer:
		public Player
{
protected:
	mt19937_64 m_rand{(random_device())()};

	int m_round_played = 0;

	high_resolution_clock::time_point m_start;

	Bid m_bid;

	Tensor tensor = torch::rand({2, 3});

public:
	RandomPlayer ( PlayerId ) {}

	void on_game_started () {  m_start = high_resolution_clock::now(); }

	void on_auctions_started ( PlayerId, CardSet )
	{
		++m_round_played;
		static uniform_int_distribution suiter(0,3);
		static discrete_distribution<uint8_t> bidder { 510, 155, 158, 100, 50.0, 19.5, 5.93, 1.41, 0.264, 0.01, 0.01, 0.01, 0.01, 0.01 };
		m_bid = { bidder(m_rand), Card::SUITS[suiter(m_rand)] };
	}

	Bid do_bid ( Auction prev )
	{
		if (m_bid.value>prev.value) { return m_bid; }
		return { 0, Card::HEARTS };
	}

	Card play_turn ( CardList, CardSet, CardSet playable )
	{
		int choice = uniform_int_distribution<int>(0, playable.size()-1)(m_rand);
		return playable[choice];
	}

	void on_game_played ( array<int, 2> )
	{
		cout << "Freq:  "<<(m_round_played/duration_cast<duration<double,ratio<1>>>(high_resolution_clock::now()-m_start).count())<<" games/s"<< endl;
	}

};
