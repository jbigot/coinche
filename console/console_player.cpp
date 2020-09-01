#include <iostream>

#include "console_player.hpp"
#include "range.hpp"

using namespace std;

void ConsolePlayer::print_trick(CardList trick)
{
	cout << "Center)  ";
	for (unsigned ii: view::iota(0, 4)) {
		PlayerId pp = m_trick_starter+ii;
		if (ii < trick.size())
			cout << pp << ": " << trick[ii] << "  ";
	}
	cout << endl;
}

vector<Card> ConsolePlayer::select_in_hand(CardSet hand, CardSet playable)
{
	cout << "HAND)  ";
	vector<Card> playable_vec;
	for (auto&& c: hand) {
		if (playable.contains(c)) {
			cout << "[" << playable_vec.size() << "]:";
			playable_vec.push_back(c);
		}
		cout << c << " ";
	}
	cout << endl;
	return playable_vec;
}

void ConsolePlayer::on_auctions_started(array<int, 2>, CardSet, PlayerId)
{
	cout << "==== New round!" << endl;
}

Bid ConsolePlayer::do_bid(Auction)
{
	return {0, Card::HEARTS};
}

void ConsolePlayer::on_auctions_done(Auction auction)
{
	cout << "   " << auction.taker << " bids " << Bid::VALUES[auction.value] << " " << auction.trump << endl;
	cout << endl;
}

void ConsolePlayer::on_trick_started(array<int, 2>, PlayerId starter)
{
	m_trick_starter = starter;
}

Card ConsolePlayer::play_turn(CardSet hand, array<int, 4>, CardList trick, CardSet playable)
{
	print_trick(trick);
	vector<Card> playable_vec = select_in_hand(hand, playable);
	int choice = -1;
	while (cin && (choice < 0 || choice >= static_cast<int>(playable_vec.size()))) {
		cout << "your choice: " << flush;
		cin >> choice;
	}
	cin.clear();
	if (choice < 0 || choice >= static_cast<int>(playable_vec.size())) {
		cout << "Error!" << endl;
	}
	return playable_vec[choice];
}

void ConsolePlayer::on_trick_played(CardList trick, PlayerId winner, array<int, 2>)
{
	print_trick(trick);
	cout << "  Winner: " << winner << endl;
	cout << endl;
}

void ConsolePlayer::on_round_played(array<CardList, 2>, array<int, 2> score, Team, array<int, 2> game_score)
{
	cout << "  Bidden: " << m_auction.taker << ": " << Bid::VALUES[m_auction.value] << " " << m_auction.trump << endl;
	cout << "  Round score:  " << Team::NS << ": " << score[Team::NS.id()] << ", " << Team::EW << ": "
		 << score[Team::EW.id()] << endl;
	cout << endl;
	cout << "   Game score:  " << Team::NS << ": " << game_score[Team::NS.id()] << ", " << Team::EW << ": "
		 << game_score[Team::EW.id()] << endl;
	cout << endl;
}
