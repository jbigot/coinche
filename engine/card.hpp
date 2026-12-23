/** \file
 * Cards and card containers.
 *
 * A Card is one byte: its suit id in bits 3–4 (SPADES 0, HEARTS 8, CLUBS 16, DIAMONDS 24) or'ed
 * with its value id in bits 0–2 (7 8 9 J Q K T A, from 0 to 7). Bit 5 set marks an invalid Card,
 * Suit or Value: that is what they are default-constructed to, and what their bool conversion
 * tests.
 */
#pragma once

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

class Suit;

class Value;

class Card;

class CardSet;

class CardList;

/// One of the four suits, Card::SPADES to Card::DIAMONDS; false when invalid
class Suit
{
	// indexed by id >> 3: SPADES, HEARTS, CLUBS, DIAMONDS
	static constexpr std::array<const char*, 4> NAMES = {"\u2660", "\u2661", "\u2663", "\u2662"};

	uint8_t m_id;

	constexpr explicit Suit(uint8_t id): m_id(id) {}

	friend class Card;

public:
	constexpr Suit(): m_id(1 << 5) {}

	constexpr uint8_t id() const { return m_id; }

	constexpr operator bool() const { return !(m_id & (1 << 5)); }

	constexpr const char* to_string() const
	{
		if ((m_id >> 3) < NAMES.size())
			return NAMES[m_id >> 3];
		return "<INVALID>";
	}

	constexpr bool operator!=(Suit s) const { return m_id != s.m_id; }

	constexpr bool operator==(Suit s) const { return m_id == s.m_id; }
};

inline std::ostream& operator<<(std::ostream& out, Suit s)
{
	return out << s.to_string();
}

/** A card value, Card::SEVEN to Card::ACE; false when invalid
 *
 * id() follows the plain order (7 8 9 J Q K T A), trump_id() the trump order (7 8 Q K T A 9 J);
 * points() and trump_points() give the card points outside and inside the trump suit.
 */
class Value
{
	static constexpr std::array<int, 8> TRUMP_ID{0, 1, 6, 7, 2, 3, 4, 5};

	static constexpr std::array<int, 8> POINTS{0, 0, 0, 2, 3, 4, 10, 11};

	static constexpr std::array<int, 8> TRUMP_POINTS{0, 0, 14, 20, 3, 4, 10, 11};

	static constexpr std::array<const char*, 8> NAMES = {"7", "8", "9", "J", "Q", "K", "T", "A"};

	uint8_t m_id;

	constexpr explicit Value(uint8_t id): m_id(id) {}

	friend class Card;

public:
	constexpr Value(): m_id(1 << 5) {}

	constexpr uint8_t id() const { return m_id; }

	constexpr operator bool() const { return !(m_id & (1 << 5)); }

	constexpr uint8_t trump_id() const { return TRUMP_ID[m_id]; }

	constexpr uint8_t points() const { return POINTS[m_id]; }

	constexpr uint8_t trump_points() const { return TRUMP_POINTS[m_id]; }

	constexpr const char* to_string() const
	{
		if (m_id < NAMES.size())
			return NAMES[m_id];
		return "<INVALID>";
	}

	constexpr bool operator!=(Value v) const { return m_id != v.m_id; }

	constexpr bool operator==(Value v) const { return m_id == v.m_id; }
};

inline std::ostream& operator<<(std::ostream& out, Value v)
{
	return out << v.to_string();
}

/// A card, packed in one byte (see the file documentation); false when invalid
class Card
{
	friend class CardSet;

	friend class CardList;

public:
	static constexpr Suit SPADES{0 << 3};

	static constexpr Suit HEARTS{1 << 3};

	static constexpr Suit CLUBS{2 << 3};

	static constexpr Suit DIAMONDS{3 << 3};

	static constexpr std::array<Suit, 4> SUITS{SPADES, HEARTS, DIAMONDS, CLUBS};

	static constexpr Value SEVEN{0};

	static constexpr Value EIGHT{1};

	static constexpr Value NINE{2};

	static constexpr Value JACK{3};

	static constexpr Value QUEEN{4};

	static constexpr Value KING{5};

	static constexpr Value TEN{6};

	static constexpr Value ACE{7};

	static constexpr std::array<Value, 8> VALUES{SEVEN, EIGHT, NINE, JACK, QUEEN, KING, TEN, ACE};

private:
	static constexpr uint8_t SUIT_MASK = 3 << 0x3;

	static constexpr uint8_t VALUE_MASK = 0x7;

	uint8_t m_id;

	constexpr explicit Card(uint8_t id): m_id(id) {}

public:
	constexpr Card(): m_id(1 << 5) {}

	constexpr Card(Suit suit, Value value): m_id(suit.id() | value.id()) {}

	constexpr uint8_t id() const { return m_id; }

	constexpr Suit suit() const { return Suit{static_cast<uint8_t>(m_id & SUIT_MASK)}; }

	constexpr Value value() const { return Value{static_cast<uint8_t>(m_id & VALUE_MASK)}; }

	constexpr operator bool() const { return !(m_id & (1 << 5)); }

	std::string to_string() const
	{
		return std::string("(") + value().to_string() + "," + suit().to_string() + ")";
	}

	constexpr bool operator!=(Card c) const { return m_id != c.m_id; }

	constexpr bool operator==(Card c) const { return m_id == c.m_id; }

	void swap(Card& c)
	{
		using std::swap;
		swap(m_id, c.m_id);
	}
};

inline std::ostream& operator<<(std::ostream& out, Card c)
{
	return out << c.to_string();
}

/** The trick order, for a given trump
 *
 * cmp(c1, c2) is true when c2, played after c1, beats it: same suit and higher (in trump order
 * for trumps), or c2 a trump and c1 not. It is not a total order: a card of another non-trump
 * suit never beats c1. Folding it over a trick from its first card gives the winner.
 */
class CardLess
{
	Suit m_trump;

public:
	CardLess(Suit trump): m_trump(trump) {}

	bool operator()(Card c1, Card c2)
	{
		if (c1.suit() == c2.suit()) {
			if (c2.suit() == m_trump) {
				return c1.value().trump_id() < c2.value().trump_id();
			}
			return c1.value().id() < c2.value().id();
		}
		if (c2.suit() == m_trump) {
			return true;
		}
		return false;
	}
};

/// Number of cards in the deck
int constexpr NB_CARDS = 32;

/// A set of cards: a 32-bit mask indexed by Card::id(), iterated in id order (suit by suit)
class CardSet
{
public:
	class Iterator;

	using key_type = Card;

	using value_type = Card;

	using size_type = uint8_t;

	using difference_type = int8_t;

	using reference = value_type;

	using const_reference = value_type;

	using iterator = Iterator;

private:
	std::bitset<32> m_cards;

public:
	constexpr CardSet(bool full = false): m_cards(full ? 0xFFFFFFFF : 0) {}

	[[nodiscard]] bool empty() const { return m_cards.none(); }

	[[nodiscard]] constexpr bool contains(Card c) const { return m_cards[c.id()]; }

	[[nodiscard]] bool contains(Suit s) const
	{
		return (m_cards & (std::bitset<32>(0xFF) << s.id())).any();
	}

	[[nodiscard]] size_type size() const noexcept { return std::bitset(m_cards).count(); }

	void clear() noexcept { m_cards = 0; }

	bool insert(Card c)
	{
		bool result = !contains(c);
		m_cards |= 1 << c.id();
		return result;
	}

	void keep_only(Suit s) { m_cards &= (0xFF << s.id()); }

	bool erase(Card c)
	{
		bool result = contains(c);
		m_cards &= ~(1 << c.id());
		return result;
	}

	void erase(Suit s) { m_cards &= ~(0xFF << s.id()); }

	CardSet& operator*=(CardSet oo)
	{
		m_cards &= oo.m_cards;
		return *this;
	}

	inline Iterator begin() const;

	inline Iterator end() const;

	inline Card front() const;

	inline Card back() const;
};

inline CardSet operator*(CardSet o1, CardSet o2)
{
	o1 *= o2;
	return o1;
}

class CardSet::Iterator
{
public:
	using difference_type = uint8_t;

	using value_type = Card;

	using pointer = Card*;

	using reference = Card;

	using iterator_category = std::forward_iterator_tag;

private:
	friend class CardSet;

	CardSet m_cards;

	Card m_current;

	Iterator(const CardSet& cards, Card current): m_cards(cards), m_current(current) {}

public:
	Card operator*() const { return m_current; }

	bool operator!=(Iterator i) { return m_current != i.m_current; }

	bool operator==(Iterator i) { return m_current == i.m_current; }

	Iterator& operator=(const Iterator&) = default;

	Iterator& operator++()
	{
		do {
			m_current = Card(m_current.id() + 1);
		} while (m_current.id() < 32 && !m_cards.contains(m_current));
		return *this;
	}

	Iterator& operator--()
	{
		do {
			m_current = Card(m_current.id() - 1);
		} while (m_current.id() > 0 && !m_cards.contains(m_current));
		return *this;
	}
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

inline Card CardSet::front() const
{
	return *begin();
}

inline Card CardSet::back() const
{
	return *(--end());
}

/// An ordered list of at most 32 cards, in a fixed-size array (no allocation)
class CardList
{
public:
	using value_type = std::array<Card, 32>::value_type;

	using size_type = std::array<Card, 32>::size_type;

	using difference_type = std::array<Card, 32>::difference_type;

	using const_reference = value_type;

	using iterator = std::array<Card, 32>::iterator;

	using const_iterator = std::array<Card, 32>::const_iterator;

private:
	std::array<Card, 32> m_cards;

	size_type m_size = 0;

public:
	constexpr CardList() {}

	template <class C>
	CardList(C begin, C end)
	{
		push_back(begin, end);
	}

	[[nodiscard]] constexpr bool empty() const { return m_size == 0; }

	[[nodiscard]] constexpr size_type size() const noexcept { return m_size; }

	[[nodiscard]] constexpr Card operator[](size_type id) const { return m_cards[id]; }

	[[nodiscard]] constexpr Card& operator[](size_type id) { return m_cards[id]; }

	void clear() noexcept { m_size = 0; }

	const_iterator begin() const { return m_cards.begin(); }

	const_iterator end() const { return m_cards.begin() + m_size; }

	iterator begin() { return m_cards.begin(); }

	iterator end() { return m_cards.begin() + m_size; }

	void push_back(const_reference c) { m_cards[m_size++] = c; }

	template <class C>
	void push_back(C begin, C end)
	{
		for (auto&& c = begin; c != end; ++c)
			push_back(*c);
	}

	const_reference back() { return m_cards[m_size - 1]; }

	void pop_back() { --m_size; }

	template <class C>
	void assign(C begin, C end)
	{
		clear();
		push_back(begin, end);
	}

	void swap(CardList& l)
	{
		using std::swap;
		size_type min_size = std::min(m_size, l.m_size);
		for (size_type ii = 0; ii < min_size; ++ii) {
			swap(m_cards[ii], l.m_cards[ii]);
		}
		for (size_type ii = min_size; ii < m_size; ++ii) {
			l.m_cards[ii] = m_cards[ii];
		}
		for (size_type ii = min_size; ii < l.m_size; ++ii) {
			m_cards[ii] = l.m_cards[ii];
		}
		swap(m_size, l.m_size);
	}
};
