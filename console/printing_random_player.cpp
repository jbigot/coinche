#include <iostream>

#include "game_info.hpp"
#include "printing_random_player.hpp"
#include "range.hpp"

using namespace std;
using namespace std::chrono;

PrintingRandomPlayer::PrintingRandomPlayer(PlayerId id): RandomPlayer(id) {}

void PrintingRandomPlayer::on_auctions_done(Auction auction)
{
	if (m_round_played % PRINT_PERIOD) return;
	cout << NAMES[auction.taker] << " bids " << Bid::VALUES[auction.value] << " "
			 << auction.trump << endl;
	cout << endl;
}

void PrintingRandomPlayer::on_trick_started(array<int, 2>, PlayerId starter)
{
	m_trick_starter = starter;
}

void PrintingRandomPlayer::on_trick_played(
				CardList trick, PlayerId winner, array<int, 2>)
{
	if (m_round_played % PRINT_PERIOD) return;
	for (unsigned ii: view::iota(0, 4)) {
		int pp = (ii + m_trick_starter) % 4;
		cout << NAMES[pp];
		if (winner == pp)
			cout << "*";
		else
			cout << " ";
		cout << ": " << trick[ii] << "  ";
	}
	cout << endl;
}

void PrintingRandomPlayer::on_round_played(array<CardList, 2>,
				array<int, 2> score, int winner, array<int, 2> game_score)
{
	if (m_round_played % PRINT_PERIOD) return;
	cout << "Round: " << NAMES[0] << "/" << NAMES[2] << (winner == 0 ? "*" : " ")
			 << ": " << score[0] << ", ";
	cout << NAMES[1] << "/" << NAMES[3] << (winner == 1 ? "*" : " ") << ": "
			 << score[1] << endl;
	cout << "Game:  " << NAMES[0] << "/" << NAMES[2] << ": " << game_score[0]
			 << ", ";
	cout << NAMES[1] << "/" << NAMES[3] << ": " << game_score[1] << endl;
	cout << endl;
	cout << "   ==== " << endl;
	cout << endl;
	cout << endl;
}

void PrintingRandomPlayer::on_game_played(array<int, 2> score)
{
	cout << "Game:  " << NAMES[0] << "/" << NAMES[2] << ": " << score[0] << ", "
			 << NAMES[1] << "/" << NAMES[3] << ": " << score[1] << endl;
	cout << endl;
	cout << endl;
	cout << "   =========" << endl;
	cout << endl;
	cout << endl;
	RandomPlayer::on_game_played(score);
}
