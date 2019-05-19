#include <algorithm>
#include <iostream>

#include "card.h"
#include "game.h"
#include "range.h"


using namespace std;

namespace {

static CardSet compute_playable(CardSet player_cards, CardList center_cards, Suit trump)
{
	// if we are playing first, we can play anything
	if ( center_cards.empty() ) {
// 		cout << "First player, all "<<(int)player_cards.size()<<" possible"<<endl;
		return player_cards;
	} else {
// 		cout << "Already "<<(int)center_cards.size()<<" cards played"<<endl;
	}
	
	
	Suit requested_suit = center_cards[0].suit();
	CardLess cmp(trump);
	
	if ( player_cards.contains(requested_suit) ) {
		// if we have suit, we must follow
		player_cards.keep_only(requested_suit);
		if ( requested_suit == trump ) {
			// trump is requested
			auto highest_card = *max_element(center_cards.begin(), center_cards.end(), cmp);
			auto my_highest_card = *max_element(player_cards.begin(), player_cards.end(), cmp);
			if ( cmp(highest_card, my_highest_card) ) {
				// we can play higher, we must do it
				for ( auto&& c: player_cards ) {
					if ( cmp(c, highest_card) ) {
						player_cards.erase(c);
					}
				}
			}
		}
	} else if ( player_cards.contains(trump) ) {
		// we don't have the requested suit, but we have trump
		auto highest_card = *max_element(center_cards.begin(), center_cards.end(), cmp);
		if ( center_cards.size() < 2 || highest_card != center_cards[center_cards.size()-2] ) {
			// we don't hold, we must play trump
			player_cards.keep_only(trump);
			auto my_highest_card = *max_element(player_cards.begin(), player_cards.end(), cmp);
			if ( cmp(highest_card, my_highest_card) ) {
				// we can play higher, we must do it
				for ( auto&& c: player_cards ) {
					if ( cmp(c, highest_card) ) {
						player_cards.erase(c);
					}
				}
			}
		}
	} else { // we have neither the requested suit, nor trump, we can play whatever
	}
	
	return player_cards;
}

} // namespace <anonymous>

template< class P >
Game<P>::Game ():
		m_rand(random_device()()),
		players{SOUTH, EAST, NORTH, WEST}
{}

template< class P >
void Game<P>::run()
{
	CardSet cards(true);
	CardList deck(cards.begin(), cards.end());
	shuffle(deck.begin(), deck.end(), m_rand);
	
	for ( auto&& p: players ) p.on_game_started(*this);
	
	// play all rounds
	PlayerId round_starter = SOUTH;
	while ( score[0] < 1500 && score[1] < 1500 ) {
		
		Round<P> round(*this, round_starter, move(deck));
		
		// increase the score of the team that won its bid
		score[round.winner] += round.bid;
	
		// next round starter
		round_starter = PlayerId((round.starter+1)%4);

		deck.assign(round.tricks[0].begin(), round.tricks[0].end());
		deck.push_back(round.tricks[1].begin(), round.tricks[1].end());
	} // end round
	
	for ( auto&& p: players ) p.on_game_ended(*this);
	
}

template< class P >
Round<P>::Round(const Game<P>& g, PlayerId p, CardList&& deck):
		RoundInfo(p),
		game(g)
{
	// cut the deck
	{
		int cut = uniform_int_distribution<int>(0, 30)(game.m_rand);
		CardList cut_deck(deck.begin()+cut, deck.end());
		cut_deck.push_back(deck.begin(), deck.begin()+cut);
		deck = move(cut_deck);
	}
	
	// deal the cards
	for ( auto&& n_card: { 3, 2, 3 } ) {
		for ( auto&& player: view::iota(0, 4) ) {
			for ( int card_id = 0; card_id < n_card; ++card_id ) {
				hands[(player+starter)%4].insert(deck.back());
				deck.pop_back();
			}
		}
	}
	
	for ( auto&& p: game.players ) p.on_round_started(*this);
	
	for ( auto&& p: game.players ) p.on_bidding_started();
	
	//TODO: bidding process
	trump = Card::SUITS[uniform_int_distribution<int>(0,3)(game.m_rand)];
	taker = PlayerId(uniform_int_distribution<int>(0,3)(game.m_rand));
	bid = BIDS[uniform_int_distribution<int>(0,8)(game.m_rand)];
	
	for ( auto&& p: game.players ) p.on_bidding_ended();
	
	// play all tricks
	PlayerId last_trick_winner = starter;
	for ( int _: view::iota(0,8) ) { (void)_; // silence unused warning
		
		Trick trick(*this, last_trick_winner);
		
		for ( auto player: view::iota(0,4) ) {
			hands[(trick.starter+player)%4].erase(trick.cards[player]);
		}
		tricks[trick.winner%2].push_back(trick.cards.begin(), trick.cards.end());
		
		// collect the trick
		score[trick.winner%2] = accumulate(trick.cards.begin(), trick.cards.end(), score[trick.winner%2],
				[this](int s, Card c){
					if ( c.suit() == trump ) return s + c.value().trump_points();
					else return s + c.value().points();
				}
		);
		
		// the next trick starter is the one that won this one
		last_trick_winner = trick.winner;
		
	} // end trick
	
	score[last_trick_winner%2] += 10;
	
	if ( score[taker%2] >= bid && score[taker%2] > score[(taker+1)%2] ) {
		winner = taker%2;
	} else {
		winner = (taker+1)%2;
	}
	
	for ( auto&& p: game.players ) p.on_round_ended(*this);
}

template< class P >
Trick<P>::Trick(const Round<P>& r, PlayerId p):
		TrickInfo(p),
		round(r)
{
	for ( auto&& p: round.game.players ) p.on_trick_started(*this);
	
	CardLess card_cmp(round.trump);
	
	// play all turns
	for ( int trick_id: view::iota(0,4) ) {
		Turn turn(*this, PlayerId((starter+trick_id)%4));
		
		cards.push_back(turn.played);
		
		// detect the card winning the trick
		if ( card_cmp(cards[(winner-starter+4)%4], cards[trick_id] ) ) {
// 			cout << "YES, "<<cards[(winner-starter+4)%4].to_string()<<"<"<<cards[trick_id].to_string()<<" => new winner!"<<endl;
			winner = turn.player;
		} else {
// 			cout << "NO,  "<<cards[(winner-starter+4)%4].to_string()<<"!<"<<cards[trick_id].to_string()<<" => keep winner!"<<endl;
		}
		
	} // turn end
	
	for ( auto&& p: round.game.players ) p.on_trick_ended(*this);
}

template< class P >
Turn<P>::Turn(const Trick<P>& r, PlayerId p):
		TurnInfo(p),
		trick(r)
{
	playable = compute_playable(trick.round.hands[player], trick.cards, trick.round.trump);
	
	for ( auto&& p: trick.round.game.players ) p.on_turn_started(*this);
	
	played = trick.round.game.players[player].play(*this);
	
	for ( auto&& p: trick.round.game.players ) p.on_turn_ended(*this);
}

template class Game<PolymorphicForwarderPlayer>;
template class Game<RandomPlayer>;
