#include <iostream>

#include "console_player.h"
#include "range.h"

using namespace std;

constexpr std::array<const char*,4> NAMES = { "SOUTH", "EAST", "NORTH", "WEST" };

void ConsolePlayer::print_center()
{
	cout << "Center)  ";
	for ( unsigned ii: view::iota(0,4) ) {
		int pp = (ii+m_trick->starter)%4;
		if ( ii<m_trick->cards.size() ) cout << NAMES[pp]<<": "<<m_trick->cards[ii].to_string()<<"  ";
	}
	cout << endl;
}

vector<Card> ConsolePlayer::select_in_hand()
{
	cout << "HAND)  ";
	vector<Card> playable;
	for ( auto&& c: m_round->hands[m_id] ) {
		if ( m_turn->playable.contains(c) ) {
			cout << "["<<playable.size()<<"]:";
			playable.push_back(c);
		}
		cout << c.to_string() + " ";
	}
	cout << endl;
	return playable;
}

void ConsolePlayer::on_round_started(const RoundInfo& round)
{
	m_round = &round;
	cout << "==== New round!"<<endl;
	cout << "   "<<NAMES[0]<<"/"<<NAMES[2]<<": "<<round.score[0]<<", "<<NAMES[1]<<"/"<<NAMES[3]<<": "<<round.score[1]<<endl;
}

void ConsolePlayer::on_bidding_ended()
{
	cout << "   "<<NAMES[m_round->taker]<<" bids "<<m_round->bid<<" "<<m_round->trump.to_string()<<endl;
	cout << endl;
}

void ConsolePlayer::on_trick_started(const TrickInfo& trick)
{
	m_trick =&trick;
}

void ConsolePlayer::on_turn_started(const TurnInfo& turn)
{
	m_turn = &turn;
}

Card ConsolePlayer::play()
{
	print_center();
	vector<Card> playable = select_in_hand();
	int choice = -1;
	while ( cin && ( choice < 0 || choice >= static_cast<int>(playable.size()) ) ) {
		cout << "your choice: "<<flush;
		cin >> choice;
	}
	cin.clear();
	if ( choice < 0 || choice >= static_cast<int>(playable.size()) ) {
		cout << "Error!"<<endl;
	}
	return playable[choice];
}

void ConsolePlayer::on_trick_ended(const TrickInfo& trick)
{
	print_center();
	cout << "  Winner: "<<NAMES[trick.winner]<<endl;
	cout << endl;
}

void ConsolePlayer::on_round_ended(const RoundInfo& round)
{
	cout << "  Bidden: "<<NAMES[round.taker]<<": "<<round.bid<<" "<<round.trump.to_string()<<endl;
	cout << "  Score:  "<<NAMES[0]<<"/"<<NAMES[2]<<": "<<m_round->score[0]<<", "<<NAMES[1]<<"/"<<NAMES[3]<<": "<<m_round->score[1]<<endl;
	cout << endl;
	cout << endl;
}
