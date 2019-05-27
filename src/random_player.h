#pragma once

#include <chrono>
#include <random>

#include "card.h"
#include "game_info.h"
#include "player.h"

using namespace std;
using namespace std::chrono;

class RandomPlayer:
		public Player
{
protected:
	mt19937_64 m_rand{(random_device())()};

	int m_round_played = 0;

	high_resolution_clock::time_point m_start;

public:
	RandomPlayer ( PlayerId ) {}

	void on_game_started () {  m_start = high_resolution_clock::now(); }

	void on_auctions_started ( PlayerId, CardSet ) { ++m_round_played; }

	Bid do_bid ( Auction ) { return { 0, Card::HEARTS }; }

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
