#include <iterator>
#include <random>

#include "round.h"

using namespace std;

Round::Round(Suit trump, Player starting_player, Deck&& deck):
		m_trump(trump),
		m_starting_player(starting_player)
{
	mt19937 rand;
	uniform_int_distribution<int> dist(0,deck.size()-1);
	
	int cut = dist(rand);
	
	using mit = move_iterator<Deck::iterator>;
	Deck cut_deck(mit(deck.begin()+cut), mit(deck.end()));
	cut_deck.insert(cut_deck.end(), mit(deck.begin()), mit(deck.end()));
	
	for ( auto&& n_card: { 3, 2, 3 } ) {
		for ( auto&& player: PLAYERS ) {
			for ( int card_id = 0; card_id < n_card; ++card_id ) {
				m_player_cards[int(player)].emplace_back(move(cut_deck.back()));
				cut_deck.pop_back();
			}
		}
	}
}

