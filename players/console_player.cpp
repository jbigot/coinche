#include <iostream>

#include "console_player.hpp"
#include "range.hpp"

using namespace std;

vector<Card> ConsolePlayer::select_in_hand(CardSet hand, CardSet playable)
{
	cout << m_id << "#   HAND)  ";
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

Bid ConsolePlayer::do_bid(Contract)
{
	return {0, Card::HEARTS};
}

Card ConsolePlayer::play_turn(GameRound const& state, array<int, 4>, CardSet playable)
{
	vector<Card> playable_vec = select_in_hand(state.hands()[m_id.id()], playable);
	int choice = -1;
	while (cin && (choice < 0 || choice >= static_cast<int>(playable_vec.size()))) {
		cout << m_id << "#   your choice: " << flush;
		cin >> choice;
	}
	cin.clear();
	if (choice < 0 || choice >= static_cast<int>(playable_vec.size())) {
		cout << m_id << "#   Error!" << endl;
	}
	return playable_vec[choice];
}
