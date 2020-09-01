#include <iostream>

#include "game_info.hpp"
#include "printing_random_player.hpp"
#include "range.hpp"

using namespace std;
using namespace std::chrono;

PrintingRandomPlayer::PrintingRandomPlayer(PlayerId id): RandomPlayer(id)
{}

void PrintingRandomPlayer::on_auctions_done(Auction auction)
{
	if (m_round_played % PRINT_PERIOD) return;
	cout << auction.taker << " bids " << Bid::VALUES[auction.value]
		 << " " << auction.trump << endl;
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
		auto pp = m_trick_starter + ii;
		cout << pp;
		if (winner == pp)
			cout << "*";
		else
			cout << " ";
		cout << ": " << trick[ii] << "  ";
	}
	cout << endl;
}

void PrintingRandomPlayer::on_round_played(array<CardList, 2>,
		array<int, 2> score, Team winner, array<int, 2> game_score)
{
	if (m_round_played % PRINT_PERIOD) return;
	cout << "Round: " << Team::NS << (winner == Team::NS ? "*" : " ") << ": " << score[Team::NS.id()] << ", " << Team::EW << (winner == Team::EW ? "*" : " ") << ": " << score[Team::EW.id()] << endl;
	cout << "Game:  " << Team::NS << ": " << game_score[Team::NS.id()] << ", " << Team::EW << ": " << game_score[Team::EW.id()] << endl;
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
