#include <iostream>

#include "game_info.hpp"
#include "printing.hpp"
#include "range.hpp"

using namespace std;

Printing::Printing(PlayerId id): Player(id), m_id(id) {}

void Printing::print_trick(CardList trick)
{
	cout << m_id << "#   Center)  ";
	for (unsigned ii: view::iota(0, 4)) {
		PlayerId pp = m_trick_starter + ii;
		if (ii < trick.size())
			cout << pp << ": " << trick[ii] << "  ";
	}
	cout << endl;
}

void Printing::on_auctions_started(std::array<int, 2>, CardSet, PlayerId)
{
	++m_round_played;
	cout << m_id << "#   ==== New round!" << endl;
}

void Printing::on_auctions_done(Contract auction)
{
	if (m_round_played % PRINT_PERIOD)
		return;
	m_auction = auction;
	cout << m_id << "#      " << auction.taker << " bids " << Bid::VALUES[auction.value] << " " << auction.trump
		 << endl;
	cout << endl;
}

void Printing::on_trick_started(array<int, 2>, PlayerId starter)
{
	m_trick_starter = starter;
}

void Printing::on_turn_started(CardSet, std::array<int, 4>, CardList trick, PlayerId player)
{
	if (player == m_id) {
		print_trick(trick);
	}
}


void Printing::on_trick_played(CardList trick, PlayerId winner, array<int, 2>)
{
	if (m_round_played % PRINT_PERIOD)
		return;
	print_trick(trick);
	cout << m_id << "#     Winner: " << winner << endl;
	cout << endl;
}

void Printing::on_round_played(
		array<CardList, 2>, array<int, 2> score, Team winner, array<int, 2> game_score)
{
	if (m_round_played % PRINT_PERIOD)
		return;

	cout << m_id << "#     Bidden: " << m_auction.taker << ": " << Bid::VALUES[m_auction.value] << " "
		 << m_auction.trump << endl;
	cout << m_id << "#     Round score:  " << Team::NS << ": " << score[Team::NS.id()] << ", " << Team::EW << ": "
		 << score[Team::EW.id()] << endl;
	cout << endl;
	cout << m_id << "#      Game score:  " << Team::NS << ": " << game_score[Team::NS.id()] << ", " << Team::EW << ": "
		 << game_score[Team::EW.id()] << endl;
	cout << endl;
}

void Printing::on_game_played(array<int, 2> score)
{
	cout << m_id << "#   Game:  " << Team::NS << ": " << score[Team::NS.id()] << ", " << Team::EW << ": "
		 << score[Team::EW.id()] << endl;
	cout << endl;
	cout << endl;
	cout << m_id << "#      =========" << endl;
	cout << endl;
	cout << endl;
}
