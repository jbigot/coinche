#include "deck.h"

Deck full_deck()
{
	Deck result;
	for ( auto&& suit: SUITS ) {
		for ( auto&& value: { 7, 8, 9, 10, 11, 12, 13, 14 } ) {
			result.emplace_back(suit, value);
		}
	}
	return result;
}

