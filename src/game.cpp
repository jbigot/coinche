#include <algorithm>

#include "card.h"
#include "game.h"
#include "range.h"

using namespace std;

namespace {

constexpr array<int, 9> BIDS = { 80, 90, 100, 110, 120, 130, 140, 150, 160 };

static CardSet compute_playable(CardSet player_cards, CardList center_cards, Suit trump)
{
	// if we are playing first, we can play anything
	if ( center_cards.empty() ) {
		return player_cards;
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

template < typename P >
GameInfo Game<P>::playGame()
{
	GameInfo game;
	
	CardSet cards(true);
	CardList deck(cards.begin(), cards.end());
	shuffle(deck.begin(), deck.end(), m_rand);
	
	for ( auto&& p: players ) p.on_game_started(game);
	
	// play all rounds
	PlayerId round_starter = SOUTH;
	while ( game.score[0] < 1500 && game.score[1] < 1500 ) {
		
		RoundInfo round = playRound(game, round_starter, move(deck));
		
		// increase the score of the team that won its bid
		round.score[round.winner] += round.bid;
	
		// next round starter
		round_starter = PlayerId((round.starter+1)%4);

		deck.assign(round.tricks[0].begin(), round.tricks[0].end());
		deck.push_back(round.tricks[1].begin(), round.tricks[1].end());
	} // end round
	
	for ( auto&& p: players ) p.on_game_ended(game);
}

template<typename P>
RoundInfo Game<P>::playRound(const GameInfo& game, PlayerId p, CardList && deck)
{
	RoundInfo round(p);
	
	// cut the deck
	{
		int cut = uniform_int_distribution<int>(0, 30)(m_rand);
		CardList cut_deck(deck.begin()+cut, deck.end());
		cut_deck.push_back(deck.begin(), deck.begin()+cut);
		deck = move(cut_deck);
	}
	
	// deal the cards
	for ( auto&& n_card: { 3, 2, 3 } ) {
		for ( auto&& player: view::iota(0, 4) ) {
			for ( int card_id = 0; card_id < n_card; ++card_id ) {
				round.hands[(player+round.starter)%4].insert(deck.back());
				deck.pop_back();
			}
		}
	}
	
	for ( auto&& p: players ) p.on_round_started(round);
	
	for ( auto&& p: players ) p.on_bidding_started();
	
	//TODO: bidding process
	round.trump = Card::SUITS[uniform_int_distribution<int>(0,3)(m_rand)];
	round.taker = PlayerId(uniform_int_distribution<int>(0,3)(m_rand));
	round.bid = BIDS[uniform_int_distribution<int>(0,8)(m_rand)];
	
	for ( auto&& p: players ) p.on_bidding_ended();
	
	// play all tricks
	PlayerId last_trick_winner = round.starter;
	for ( int _: view::iota(0,8) ) { (void)_; // silence unused warning
		
		TrickInfo trick = playTrick(game, round, last_trick_winner);
		
		for ( auto player: view::iota(0,4) ) {
			round.hands[(trick.starter+player)%4].erase(trick.cards[player]);
		}
		round.tricks[trick.winner%2].push_back(trick.cards.begin(), trick.cards.end());
		
		// collect the trick
		round.score[trick.winner%2] = accumulate(trick.cards.begin(), trick.cards.end(), round.score[trick.winner%2],
				[round](int s, Card c){
					if ( c.suit() == round.trump ) return s + c.value().trump_points();
					else return s + c.value().points();
				}
		);
		
		// the next trick starter is the one that won this one
		last_trick_winner = trick.winner;
		
	} // end trick
	
	round.score[last_trick_winner%2] += 10;
	
	if ( round.score[round.taker%2] >= round.bid && round.score[round.taker%2] > round.score[(round.taker+1)%2] ) {
		round.winner = round.taker%2;
	} else {
		round.winner = (round.taker+1)%2;
	}
	
	for ( auto&& p: players ) p.on_round_ended(round);
}

template<typename P>
TrickInfo Game<P>::playTrick ( const GameInfo& game, const RoundInfo& round, PlayerId p )
{
	TrickInfo trick(p);
	
	for ( auto&& p: players ) p.on_trick_started(trick);
	
	CardLess card_cmp(round.trump);
	
	// play all turns
	for ( int turn_id : view::iota(0,4) ) {
		TurnInfo turn = playTurn(game, round, trick, PlayerId((trick.starter+ turn_id)%4));
		
		trick.cards.push_back(turn.played);
		
		// detect the card winning the trick
		if ( card_cmp(trick.cards[(trick.winner-trick.starter+4)%4], trick.cards[turn_id] ) ) {
			trick.winner = turn.player;
		}
		
	} // turn end
	
	for ( auto&& p: players ) p.on_trick_ended(trick);
}

template<typename P>
TurnInfo Game<P>::playTurn(const GameInfo& game, const RoundInfo& round, const TrickInfo& trick, PlayerId p)
{
	TurnInfo turn(p);
	
	turn.playable = compute_playable(round.hands[turn.player], trick.cards, round.trump);
	
	for ( auto&& p: players ) p.on_turn_started(turn);
	
	turn.played = players[turn.player].play(turn);
	
	for ( auto&& p: players ) p.on_turn_ended(turn);
}

template class Game<PolymorphicForwarderPlayer>;

template class Game<RandomPlayer>;
