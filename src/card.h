#pragma once

#include <array>
#include <bitset>
#include <cstdint>
#include <string>
#include <vector>

using namespace std;

class Suit;

class Value;

class Card;

class CardSet;

using CardList = vector<Card>;

class Suit
{
	static constexpr array<const char*, 4> NAMES = { "\u2660", "\u2661", "\u2662", "\u2663" };
	
	uint8_t m_id;
	
	constexpr Suit(uint8_t id): m_id(id) {}
	
	friend class Card;
	
public:
	constexpr uint8_t id() const { return m_id; }
	
	constexpr const char* to_string() const { return NAMES[m_id>>3]; }
	
	constexpr bool operator!= ( Suit s ) const { return m_id != s.m_id; }
	
	constexpr bool operator== ( Suit s ) const { return m_id == s.m_id; }
	
};

class Value
{
	static constexpr array<int, 8> TRUMP_ID { 0, 1, 6, 4, 7, 2, 3, 5 };
	
	static constexpr array<int, 8> POINTS { 0, 0, 0, 2, 3, 4, 10, 11 };
	
	static constexpr array<int, 8> TRUMP_POINTS { 0, 0, 3, 4, 10, 11, 14, 20 };
	
	static constexpr array<const char*, 8> NAMES = { "7", "8", "9", "J", "Q", "K", "10", "A" };
	
	uint8_t m_id;
	
	constexpr Value(uint8_t id): m_id(id) {}
	
	friend class Card;
	
public:
	constexpr uint8_t id() const { return m_id; }
	
	constexpr uint8_t trump_id() const { return TRUMP_ID[m_id]; }
	
	constexpr uint8_t points() const { return POINTS[m_id]; }
	
	constexpr uint8_t trump_points() const { return TRUMP_POINTS[m_id]; }
	
	constexpr const char* to_string() const { return NAMES[m_id]; }
	
	constexpr bool operator!= ( Value v ) const { return m_id != v.m_id; }
	
	constexpr bool operator== ( Value v ) const { return m_id == v.m_id; }
	
};

class Card
{
public:
	using Suit = ::Suit;
	
	using Value = ::Value;
	
	friend class CardSet;
	
	static constexpr Suit SPADES{0<<3};
	
	static constexpr Suit HEARTS{1<<3};
	
	static constexpr Suit CLUBS{2<<3};
	
	static constexpr Suit DIAMONDS{3<<3};
	
	static constexpr array<Suit, 4> SUITS { SPADES, HEARTS, DIAMONDS, CLUBS };
	
	static constexpr Value SEVEN{0};
	
	static constexpr Value EIGHT{1};
	
	static constexpr Value NINE{2};
	
	static constexpr Value JACK{3};
	
	static constexpr Value QUEEN{4};
	
	static constexpr Value KING{5};
	
	static constexpr Value TEN{6};
	
	static constexpr Value ACE{7};
	
	static constexpr array<Value, 8> VALUES { SEVEN, EIGHT, NINE, JACK, QUEEN, KING, TEN, ACE };
	
private:
	static constexpr uint8_t SUIT_MASK = 3<<0x3;
	
	static constexpr uint8_t VALUE_MASK = 0x7;
	
private:
	uint8_t m_id;
	
	constexpr Card ( Suit suit, Value value ): m_id(suit.id()|value.id()) {}
	
	constexpr Card ( uint8_t id ): m_id(id) {}
	
public:
	constexpr uint8_t id() const { return m_id; }
	
	constexpr Suit suit() const { return m_id & SUIT_MASK; }
	
	constexpr Value value() const { return m_id & VALUE_MASK; }
	
	string to_string() const { return string("(")+value().to_string()+","+suit().to_string()+")"; }
	
	constexpr bool operator!= ( Card c ) const { return m_id != c.m_id; }
	
	constexpr bool operator== ( Card c ) const { return m_id == c.m_id; }
	
};

class CardLess
{
	Suit m_trump;
	
public:
	CardLess ( Suit trump ): m_trump(trump) {}
	
	bool operator() ( Card c1, Card c2 ) {
		if ( c1.suit() == c2.suit() ) {
			if ( c1.suit() == m_trump ) {
				return c1.value().trump_id() < c2.value().trump_id();
			} else {
				return c1.value().id() < c2.value().id();
			}
		}
		if ( c2.suit() == m_trump ) {
			return true;
		}
		return false;
	}
	
};

class CardSet
{
public:
	class Iterator;
	
	using key_type = Card;
	
	using  value_type = Card;
	
	using  size_type = uint8_t;
	
	using  difference_type = int8_t;
	
	using reference = value_type;
	
	using const_reference = value_type;
	
	using iterator = Iterator;
	
private:
	bitset<32> m_cards;
	
public:
	constexpr CardSet ( bool full=false ): m_cards(full?0xFFFFFFFF:0) {}
	
	[[nodiscard]] bool empty () const { return m_cards.none(); }
	
	[[nodiscard]] constexpr bool contains( Card c ) const { return m_cards[c.id()]; }
	
	[[nodiscard]] bool contains ( Suit s ) const { return (m_cards&(bitset<32>(0xFF)<<s.id())).any(); }
	
	[[nodiscard]] size_type size() const noexcept { return bitset(m_cards).count(); }
	
	[[nodiscard]] Card operator[] ( uint8_t ) const {
		int cid = 0;
		while ( !m_cards[cid] ) {
			++cid;
		}
		return cid;
	}
	
	void clear () noexcept { m_cards = 0; }
	
	bool insert ( Card c ) { bool result = !contains(c); m_cards |= 1<<c.id(); return result; }
	
	void keep_only ( Suit s ) { m_cards &= ( 0xFF<<s.id() ); }
	
	bool erase ( Card c ) { bool result = contains(c); m_cards &= ~( 1<<c.id() ); return result; }
	
	void erase ( Suit s ) { m_cards &= ~( 0xFF<<s.id() ); }
	
	inline Iterator begin() const;
	
	inline Iterator end() const;
	
};

class CardSet::Iterator
{
public:
	using difference_type = uint8_t;
	
	using value_type = Card;
	
	using pointer = Card*;
	
	using reference = Card;
	
	using iterator_category = forward_iterator_tag;

private:
	friend class CardSet;
	
	CardSet m_cards;
	
	Card m_current;
	
	Iterator ( const CardSet& cards, Card current ): m_cards(cards), m_current(current) {}
	
public:
	Card operator* () const { return m_current; }
	
	bool operator!= (Iterator i) { return m_current != i.m_current; }
	
	bool operator== (Iterator i) { return m_current == i.m_current; }
	
	Iterator& operator= ( const Iterator& ) = default;
	
	Iterator& operator++ () { do { m_current = Card(m_current.id()+1); } while ( m_current.id()<32 && !m_cards.contains(m_current) );  return *this; }
	
};

inline CardSet::Iterator CardSet::begin() const
{
	Iterator result{*this, Card(-1)};
	return ++result;
}

inline CardSet::Iterator CardSet::end() const
{
	return Iterator{*this, Card(32)};
}

