#pragma once

#include <array>

using namespace std;

class Card
{
public:
	enum Suit { SPADES, HEARTS, CLUBS, DIAMONDS };
	
	enum Value { SEVEN, EIGHT, NINE, TEN, JACK, QUEEN, KING, ACE };
	
private:
	Suit m_suit;
	
	int m_value;
	
public:
	Card(Suit suit, int value): m_suit(suit), m_value(value) {}
	
	Suit suit() const { return m_suit; }
	
	int value() const { return m_value; }
	
};

constexpr array<Card::Suit, 4> SUITS { Card::SPADES, Card::HEARTS, Card::CLUBS, Card::DIAMONDS };

constexpr array<Card::Value, 8> NORMAL_VALUES { Card::SEVEN, Card::EIGHT, Card::NINE, Card::JACK, Card::QUEEN, Card::KING, Card::TEN, Card::ACE };

constexpr array<int, 8> NORMAL_POINTS { 0, 0, 0, 2, 3, 4, 10, 11 };

constexpr array<int, 8> NORMAL_ORDER { 0, 1, 2, 6, 3, 4, 5, 7 };

constexpr array<Card::Value, 8> TRUMP_VALUES { Card::SEVEN, Card::EIGHT, Card::QUEEN, Card::KING, Card::TEN, Card::ACE, Card::NINE, Card::JACK };

constexpr array<int, 8> TRUMP_POINTS { 0, 0, 3, 4, 10, 11, 14, 20 };

constexpr array<int, 8> TRUMP_ORDER { 0, 1, 6, 4, 7, 2, 3, 5 };
