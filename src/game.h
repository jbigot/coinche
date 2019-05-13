#pragma once

#include <array>
#include <functional>
#include <random>
#include <string>
#include <unordered_set>

#include "card.h"
#include "main_loop.h"

using namespace std;

class Player;

class Game;

class Hand
{
	friend class Game;
	
	Game& m_game;
	
	Player* m_player;
	
	CardSet m_cards;
	
	CardSet m_playable_cards;
	
	Hand ( Game& game ): m_game(game), m_player(nullptr) {}
	
	void compute_playable ();
	
public:
	CardSet cards () const { return m_cards; }
	
	CardSet playable () const { return m_playable_cards; }
	
	bool playable ( Card c ) const { return m_playable_cards.contains(c); }
	
	Game& game () { return m_game; }
	
	void register_player ( Player* player ) { m_player = player; }
	
	void play ( Card c );
	
};

class Game
{
	friend class Hand;
	
public:
	static constexpr array<int, 9> BIDS = { 82, 90, 100, 110, 120, 130, 140, 150, 160 };
	
private:
	MainLoop& m_loop;
	
	mt19937 m_rand;
	
	array<Hand, 4> m_hands;
	
	// information of a game
	
	array<int, 2> m_score;
	
	// information of a round
	
	int m_round_starter;
	
	Suit m_trump;
	
	int m_taker;
	
	int m_bid;
	
	array<CardList, 2> m_tricks;
	
	array<int, 2> m_round_score;
	
	// information of a trick
	
	int m_trick_starter;
	
	int m_trick_winner;
	
	// information about a turn
	
	int m_current_player;
	
	CardList m_center_cards;
	
	// automata management
	
	void start_round ();
	
	void cardplay_round ();
	
	void start_trick ();
	
	void start_turn ();
	
	void end_turn ();
	
	void collect_trick ();
	
	void end_trick ();
	
	void end_round ();
	
public:
	Game ( MainLoop& l );
	
	array<Hand, 4>& hands() { return m_hands; }
	
	// information of a game
	
	array<int, 2> score () const { return m_score; }
	
	// information of a round
	
	int round_starter () const { return m_round_starter; }
	
	Suit trump() const { return m_trump; }
	
	int taker () const { return m_taker; }
	
	int bid () const { return m_bid; }
	
	const array<CardList, 2>& tricks () const { return m_tricks; }
	
	array<int, 2> round_score () const { return m_round_score; }
	
	// information of a trick
	
	int trick_starter () const { return m_trick_starter; }
	
	const CardList& center_cards() const { return m_center_cards; }
	
	int trick_winner () const { return m_trick_winner; }
	
	// information on a turn
	
	int current_player () const { return m_current_player; }
	
};
