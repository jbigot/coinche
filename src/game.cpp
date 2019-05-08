#include <algorithm>
#include <random>

#include "range.h"

#include "game.h"

using namespace std;

Game::Game():
		m_trump(Card::HEARTS)
{
	Deck deck = full_deck();
	shuffle( deck.begin(), deck.end(), mt19937(random_device()()));
	
	mt19937 rand( (random_device()()) );
	uniform_int_distribution<int> dist(0,deck.size()-1);
	int cut = dist(rand);
	
	Deck cut_deck(deck.begin()+cut, deck.end());
	cut_deck.insert(cut_deck.end(), deck.begin(), deck.end());
	
	for ( auto&& n_card: { 3, 2, 3 } ) {
		for ( auto&& player: view::iota(0, 4) ) {
			for ( int card_id = 0; card_id < n_card; ++card_id ) {
				m_player_cards[int(player)].push_back(cut_deck.back());
				cut_deck.pop_back();
			}
		}
	}
}
