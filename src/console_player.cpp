#include <iostream>

#include "console_player.h"
#include "game.h"
#include "range.h"

using namespace std;

ConsolePlayer::ConsolePlayer ( Hand& hand ):
		Player(hand)
{
}

void ConsolePlayer::on_round_started(Suit trump)
{
	cout << "\n==== New round!\n   Trump is "<<game().trump().to_string()<<"\n"<<endl;
}

constexpr std::array<const char*,4> NAMES = { "SOUTH", "EAST", "NORTH", "WEST" };

void ConsolePlayer::print_center()
{
	cout << "Center)  ";
	for ( int ii: view::iota(0,4) ) {
		int pp = (ii+game().first_player())%4;
		if ( ii<game().center_cards().size() ) cout << NAMES[pp]<<": "<<game().center_cards()[ii].to_string()<<"  ";
	}
	cout << endl;
}


void ConsolePlayer::on_trick_closed ( int winner )
{
	print_center();
	cout << "  Winner: "<<NAMES[(game().first_player()+winner)%4]<<endl<<endl;
}

vector<Card> ConsolePlayer::print_hand()
{
	cout << "HAND)  ";
	vector<Card> playable;
	for ( auto&& c: hand().cards() ) {
		if ( hand().playable(c) ) {
			cout << "["<<playable.size()<<"]:";
			playable.push_back(c);
		}
		cout << c.to_string() + " ";
	}
	cout << endl;
	return playable;
}


void ConsolePlayer::on_turn_started()
{
	print_center();
	vector<Card> playable = print_hand();
	int choice = -1;
	while ( cin && (choice <0 || choice>=playable.size()) ) {
		cout << "your choice: "<<flush;
		cin >> choice;
	}
	cin.clear();
	if ( choice >=0 && choice<playable.size() ) {
		cout << "You chose: "<<playable[choice].to_string()<<endl;
		hand().play(playable[choice]);
	} else {
		cout << "Error!"<<endl;
	}
}


