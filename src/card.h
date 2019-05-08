#pragma once

#include "suit.h"

class Card
{
	Suit m_suit;
	
	int m_value;
	
public:
	Card(Suit suit, int value): m_suit(suit), m_value(value) {}
	
	Suit suit() const { return m_suit; }
	
	int value() const { return m_value; }
	
};
