#pragma once

#include <array>
#include <functional>
#include <random>
#include <string>
#include <unordered_set>

#include "card.h"

using namespace std;

class Player;

class Game;

class Hand
{
	friend class Game;
	
	Game& m_game;
	
	Player* m_player;
	
	CardSet m_cards;
	
	mutable CardSet m_playable_cards;
	
	mutable bool m_playable_utd;
	
	Hand ( Game& game ): m_game(game), m_player(nullptr), m_playable_utd(false) {}
	
public:
	CardSet cards () const { return m_cards; }
	
	CardSet playable () const;
	
	bool playable ( Card c ) const { playable(); return m_playable_cards.contains(c); }
	
	Game& game () { return m_game; }
	
	const Game& game () const { return m_game; }
	
	void deal ( Card c ) { m_cards.insert(c); m_playable_utd = false; }
	
	void play ( Card c );
	
	void register_player ( Player* player ) { m_player = player; }
	
};

class Game
{
	friend class Hand;
	
	mt19937 m_rand;
	
	array<CardList, 2> m_tricks;
	
	array<Hand, 4> m_hands;
	
	CardList m_center_cards;
	
	Suit m_trump;
	
	int m_first_player;
	
	void deal ( CardList deck );
	
	void start_round ();
	
public:
	Game();
	
	Card::Suit trump() const { return m_trump; }
	
	array<Hand, 4>& hands() { return m_hands; }
	
	Hand& hand ( int n ) { return m_hands[(n+m_first_player)%4]; }
	
	int first_player () const { return m_first_player; }
	
	const CardList& center_cards() const { return m_center_cards; }
	
	void start ();
	
};
