#include <algorithm>
#include <functional>
#include <iostream>
#include <random>

#include "card.h"
#include "game.h"
#include "player.h"
#include "range.h"

using namespace std;

void Hand::compute_playable()
{
	if ( &m_game.m_hands[m_game.current_player()] != this ) { // it is not our turn
		m_playable_cards.clear();
		return;
	}
	
	m_playable_cards = m_cards;
	
	// if we are playing first, we can play anything
	if ( m_game.center_cards().empty() ) return;
	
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
}

void Hand::play(Card c)
{
	if ( !playable(c) ) return;
	m_game.m_center_cards.push_back(c);
	m_cards.erase(c);
	for ( auto&& hand: m_game.m_hands ) {
		hand.compute_playable();
	}
	
	// notify everyone
	for ( auto&& hand: m_game.m_hands ) {
		m_game.m_loop.call([&hand](){
			if (hand.m_player) hand.m_player->on_turn_ended();
		});
	}
	
	// next step
	m_game.m_loop.call([this](){
		m_game.end_turn();
	});
}

Game::Game ( MainLoop& l ):
		m_loop(l),
		m_rand(random_device()()),
		m_hands{*this, *this, *this, *this},
		m_score({0, 0}),
		m_round_starter(0),
		m_trump(Card::HEARTS)
{
	CardSet cards(true);
	m_tricks[0].insert(m_tricks[0].end(), cards.begin(), cards.end());
	shuffle( m_tricks[0].begin(), m_tricks[0].end(), m_rand);
	m_loop.call([this](){
		start_round();
	});
}

void Game::start_round ()
{
	m_trick_starter = m_round_starter;
	
	// collect cards and cut the deck
	CardList& deck = m_tricks[0];
	deck.insert(deck.end(), m_tricks[1].begin(), m_tricks[1].end());
	m_tricks[1].clear();
	int cut = uniform_int_distribution<int>(0,deck.size()-2)(m_rand);
	CardList cut_deck(deck.begin()+cut, deck.end());
	cut_deck.insert(cut_deck.end(), deck.begin(), deck.end());
	m_tricks[0].clear();
	
	// deal the cards
	for ( auto&& n_card: { 3, 2, 3 } ) {
		for ( auto&& player: view::iota(0, 4) ) {
			for ( int card_id = 0; card_id < n_card; ++card_id ) {
				m_hands[(player+m_trick_starter)%4].m_cards.insert(cut_deck.back());
				cut_deck.pop_back();
			}
		}
	}
	
	// notify everyone
	for ( auto&& hand: m_hands ) {
		m_loop.call([&hand](){
			if (hand.m_player) hand.m_player->on_round_started();
		});
	}
	
	// next step
	m_loop.call([this](){
		cardplay_round();
	});
}

void Game::cardplay_round()
{
	//TODO: bidding process
	m_trump = Card::SUITS[uniform_int_distribution<int>(0,3)(m_rand)];
	m_taker = uniform_int_distribution<int>(0,3)(m_rand);
	m_bid = BIDS[uniform_int_distribution<int>(0,8)(m_rand)];
	
	m_trick_starter = m_round_starter;
	
	// notify everyone
	for ( auto&& hand: m_hands ) {
		m_loop.call([&hand](){
			if (hand.m_player) hand.m_player->on_round_cardplay();
		});
	}
	
	// next step
	m_loop.call([this](){
		start_trick();
	});
}

void Game::start_trick()
{
	m_current_player = m_trick_starter;
	
	// notify everyone
	for ( auto&& hand: m_hands ) {
		m_loop.call([&hand](){
			if (hand.m_player) hand.m_player->on_trick_started();
		});
	}
	
	// next step
	m_loop.call([this](){
		start_turn();
	});
}

void Game::start_turn()
{
	for ( auto&& hand: m_hands ) {
		hand.compute_playable();
	}
	
	// notify everyone
	for ( auto&& hand: m_hands ) {
		m_loop.call([&hand](){
			if ( hand.m_player ) hand.m_player->on_turn_started();
		});
	}
	
	// next step happens on play
}

void Game::end_turn()
{
	if ( m_center_cards.size() < 4 ) {
		m_current_player = (m_current_player+1)%4;
		
		// next step
		m_loop.call([this](){
			start_turn();
		});
	} else {
		// detect the card winning the trick
		CardLess cmp(trump());
		m_trick_winner = 0;
		for ( int card: view::iota(1,4) ) {
			if ( cmp(m_center_cards[m_trick_winner], m_center_cards[card] ) ) {
				m_trick_winner = card;
			}
		}
		m_trick_winner = (m_trick_winner + m_trick_starter)%4;
		
		// notify everyone
		for ( auto&& hand: m_hands ) {
			m_loop.call([&hand](){
				if ( hand.m_player ) hand.m_player->on_trick_ended();
			});
		}
		
		m_loop.call([this](){
			end_trick();
		});
	}
}

void Game::end_trick ()
{
	auto&& tricks = m_tricks[m_trick_winner%2];
	tricks.insert(tricks.end(), center_cards().begin(), center_cards().end());
	m_center_cards.clear();
	m_trick_starter = m_trick_winner;
	
	if ( m_tricks[0].size()+m_tricks[1].size() < 32 ) {
		m_loop.call([this](){
			start_trick();
		});
	} else {
		m_round_score[0] = accumulate(m_tricks[0].begin(), m_tricks[0].end(), 0, [this](int s, Card c){
			if ( c.suit() == m_trump ) return s + c.value().trump_points();
			else return s + c.value().points();
		});
		m_round_score[1] = accumulate(m_tricks[1].begin(), m_tricks[1].end(), 0, [this](int s, Card c){
			if ( c.suit() == m_trump ) return s + c.value().trump_points();
			else return s + c.value().points();
		});
		
		// notify everyone
		for ( auto&& hand: m_hands ) {
			m_loop.call([&hand](){
				if ( hand.m_player ) hand.m_player->on_round_ended();
			});
		}
		
		// next step
		m_loop.call([this](){
			end_round();
		});
	}
}

void Game::end_round()
{
	if ( m_round_score[m_taker%2] >= m_bid ) {
		m_score[m_taker%2] += m_bid;
	} else {
		m_score[(m_taker+1)%2] += m_bid;
	}
	m_round_starter = (m_round_starter+1)%4;
	
	// next step
	m_loop.call([this](){
		start_round();
	});
}
