#pragma once

class Hand
{
	Deck m_cards;
public:
	Deck& cards() { return m_cards; }
	
	void play(Card c);
	
};
