#pragma once

#include <array>

#include "card.h"
#include "deck.h"

using namespace std;

class Game
{
	Card::Suit m_trump;
	
	int m_first_player;
	
	array<Deck, 4> m_player_cards;
	
	array<Deck, 2> m_tricks;
	
	Deck m_center_cards;
	
public:
	Game();
	
	Card::Suit trump() const { return m_trump; }
	
	array<Deck, 4>& player_cards() { return m_player_cards; }
	
	Deck& center_cards() { return m_center_cards; }
	
};
