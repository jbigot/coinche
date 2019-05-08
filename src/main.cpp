#include <iostream>

#include "game.h"

using namespace std;

ostream& operator<< ( ostream& out, Card::Suit s )
{
	switch(s) {
	case Card::HEARTS:
		return out<<"Hearts";
	case Card::CLUBS:
		return out<<"Clubs";
	case Card::DIAMONDS:
		return out<<"Diamonds";
	case Card::SPADES:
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
	Game g;
	for ( auto&& card: g.player_cards()[0] ) {
		cout << card<<endl;
	}
}
