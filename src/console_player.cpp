#include <iostream>

#include "console_player.h"
#include "game.h"
#include "range.h"

using namespace std;

constexpr std::array<const char*,4> NAMES = { "SOUTH", "EAST", "NORTH", "WEST" };

void ConsolePlayer::print_center()
{
	cout << "Center)  ";
	for ( unsigned ii: view::iota(0,4) ) {
		int pp = (ii+game().trick_starter())%4;
		if ( ii<game().center_cards().size() ) cout << NAMES[pp]<<": "<<game().center_cards()[ii].to_string()<<"  ";
	}
	cout << endl;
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

void ConsolePlayer::on_round_started()
{
	cout << "==== New round!"<<endl;
	cout << "   "<<NAMES[0]<<"/"<<NAMES[2]<<": "<<game().score()[0]<<", "<<NAMES[1]<<"/"<<NAMES[3]<<": "<<game().score()[1]<<endl;
}

void ConsolePlayer::on_round_cardplay()
{
	cout << "   "<<NAMES[game().taker()]<<" bids "<<game().bid()<<" "<<game().trump().to_string()<<endl;
	cout << endl;
}

void ConsolePlayer::on_turn_started()
{
	if ( &game().hands()[game().current_player()] != &hand() ) return;
	print_center();
	vector<Card> playable = print_hand();
	int choice = -1;
	while ( cin && (choice <0 || choice>=static_cast<int>(playable.size())) ) {
		cout << "your choice: "<<flush;
		cin >> choice;
	}
	cin.clear();
	if ( choice >=0 && choice<static_cast<int>(playable.size()) ) {
		hand().play(playable[choice]);
	} else {
		cout << "Error!"<<endl;
	}
}

void ConsolePlayer::on_trick_ended ()
{
	print_center();
	cout << "  Winner: "<<NAMES[game().trick_winner()]<<endl;
	cout << endl;
}

void ConsolePlayer::on_round_ended()
{
	cout << "  Bidden: "<<NAMES[game().taker()]<<": "<<game().bid()<<" "<<game().trump().to_string()<<endl;
	cout << "  Score:  "<<NAMES[0]<<"/"<<NAMES[2]<<": "<<game().round_score()[0]<<", "<<NAMES[1]<<"/"<<NAMES[3]<<": "<<game().round_score()[1]<<endl;
	cout << endl;
	cout << endl;
}
