#pragma once

#include <array>

#include "card.h"
#include "deck.h"
#include "hand.h"

using namespace std;

class Game
{
	Card::Suit m_trump;
	
	int m_first_player;
	
	array<Hand, 4> m_hands;
	
	array<Deck, 2> m_tricks;
	
	Deck m_center_cards;
	
public:
	Game();
	
	Card::Suit trump() const { return m_trump; }
	
	array<Hand, 4>& hands() { return m_hands; }
	
	Hand& hand(int n) { return m_hands[n]; }
	
	Deck& center_cards() { return m_center_cards; }
	
};
