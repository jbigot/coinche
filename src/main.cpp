#include <iostream>

#include "round.h"

using namespace std;

ostream& operator<< ( ostream& out, Suit s )
{
	switch(s) {
	case Suit::HEARTS:
		return out<<"Hearts";
	case Suit::CLUBS:
		return out<<"Clubs";
	case Suit::DIAMONDS:
		return out<<"Diamonds";
	case Suit::SPADES:
		return out<<"Spades";
	}
}

ostream& operator<< ( ostream& out, const Card& c )
{
	switch ( c.value() ) {
	case 11:
		out << "Jack";
		break;
	case 12:
		out << "Queen";
		break;
	case 13:
		out << "King";
		break;
	case 14:
		out << "Ace";
		break;
	default:
		out << c.value();
	}
	return out << " of "<<c.suit();
}

int main()
{
	Round r(Suit::HEARTS, Player::SOUTH, full_deck());
	for ( auto&& card: r.player_cards()[0] ) {
		cout << card<<endl;
	}
}
