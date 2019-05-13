#include <iostream>
#include <algorithm>
#include <functional>
#include <random>

#include "card.h"
#include "game.h"
#include "player.h"
#include "range.h"

using namespace std;

CardSet Hand::playable() const
{
	if ( m_playable_utd ) return m_playable_cards;
	m_playable_utd = true;
	
	// is it our turn
	if ( &m_game.hand(m_game.center_cards().size()) != this ) {
		m_playable_cards.clear();
		return m_playable_cards;
	}
	
	m_playable_cards = m_cards;
	
	// if we are playing first, we can play anything
	if ( m_game.center_cards().empty() ) return m_playable_cards;
	
	Suit requested_suit = m_game.center_cards()[0].suit();
	
	if ( m_playable_cards.contains(requested_suit) ) { // if we have suit, we must follow
		m_playable_cards.keep_only(requested_suit);
		if ( requested_suit == m_game.trump() ) { // at trump we must go higher if we can
			auto highest_card = *max_element(m_game.center_cards().begin(), m_game.center_cards().end(), CardLess(m_game.trump()));
			auto my_highest_card = *max_element(m_playable_cards.begin(), m_playable_cards.end(), CardLess(m_game.trump()));
			if ( CardLess(m_game.trump())(highest_card, my_highest_card) ) {
				for ( auto&& c: m_playable_cards ) {
					if ( CardLess(m_game.trump())(c, highest_card) ) {
						m_playable_cards.erase(c);
					}
				}
			}
		}
	} else if ( m_playable_cards.contains(m_game.trump()) ) { // if we have trump, we must play it, except if we already hold
		auto highest_card = *max_element(m_game.center_cards().begin(), m_game.center_cards().end(), CardLess(m_game.trump()));
		if ( m_game.center_cards().size() < 2 || highest_card != m_game.center_cards()[m_game.center_cards().size()-2] ) {
			// we don't hold, we must play higher if we can
			auto my_highest_card = *max_element(m_playable_cards.begin(), m_playable_cards.end(), CardLess(m_game.trump()));
			if ( CardLess(m_game.trump())(highest_card, my_highest_card) ) {
				m_playable_cards.keep_only(m_game.trump());
				for ( auto&& c: m_playable_cards ) {
					if ( CardLess(m_game.trump())(c, highest_card) ) {
						m_playable_cards.erase(c);
					}
				}
			}
		}
	} else { // we have neither the requested suit, nor trump, we can play whatever
	}
	return m_playable_cards;
}

void Hand::play(Card c)
{
	if ( !playable(c) ) return;
	m_game.m_center_cards.push_back(c);
	m_cards.erase(c);
	m_playable_utd = false;
	for ( auto&& hand: m_game.m_hands ) {
		if ( hand.m_player ) hand.m_player->on_card_played();
	}
	if ( m_game.m_center_cards.size() == 4 ) {
		int winner=0;
		CardLess cmp(m_game.trump());
		for ( int ii: view::iota(1,4) ) {
			if ( cmp(m_game.m_center_cards[winner], m_game.m_center_cards[ii] ) ) {
				winner = ii;
			}
		}
		for ( auto&& hand: m_game.m_hands ) {
			if ( hand.m_player ) hand.m_player->on_trick_closed(winner);
		}
		auto&& tricks = m_game.m_tricks[m_game.m_first_player%2];
		tricks.insert(tricks.end(), m_game.center_cards().begin(), m_game.center_cards().end());
		m_game.m_center_cards.clear();
		m_game.m_first_player = (m_game.m_first_player+winner)%4;
	}
	m_game.hand(m_game.center_cards().size()).m_player->on_turn_started();
}

Game::Game ():
		m_rand(random_device()()),
		m_hands{*this, *this, *this, *this},
		m_trump(Card::HEARTS),
		m_first_player(-1)
{
}

void Game::start()
{
	CardSet cards(true);
	CardList deck(cards.begin(), cards.end());
	shuffle( deck.begin(), deck.end(), m_rand);
	
	deal(deck);
	start_round();
	hand(center_cards().size()).m_player->on_turn_started();
}


void Game::deal ( CardList deck )
{
	m_first_player = (m_first_player+1)%4;
	
	int cut = uniform_int_distribution<int>(0,deck.size()-1)(m_rand);
	
	CardList cut_deck(deck.begin()+cut, deck.end());
	cut_deck.insert(cut_deck.end(), deck.begin(), deck.end());
	
	for ( auto&& n_card: { 3, 2, 3 } ) {
		for ( auto&& player: view::iota(0, 4) ) {
			for ( int card_id = 0; card_id < n_card; ++card_id ) {
				hand(player).deal(cut_deck.back());
				cut_deck.pop_back();
			}
		}
	}
	int rank = 0;
	for ( auto&& hand: m_hands ) {
		if (hand.m_player) hand.m_player->on_round_dealt(rank++);
	}
	hand(center_cards().size()).m_player->on_turn_started();
}

void Game::start_round()
{
	//TODO:
	m_trump = Card::SUITS[uniform_int_distribution<int>(0,4)(m_rand)];
	for ( auto&& hand: m_hands ) {
		if (hand.m_player) hand.m_player->on_round_started(m_trump);
	}
}

