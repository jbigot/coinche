#include <algorithm>

#include "card.h"
#include "game.h"
#include "range.h"

using namespace std;

namespace
{

static CardSet compute_playable( CardSet player_cards, CardList center_cards, Suit trump )
{
	// if we are playing first, we can play anything
	if ( center_cards.empty() )
	{
		return player_cards;
	}

	Suit requested_suit = center_cards[0].suit();
	CardLess cmp( trump );

	if ( player_cards.contains( requested_suit ) )
	{
		// if we have suit, we must follow
		player_cards.keep_only( requested_suit );
		if ( requested_suit == trump )
		{
			// trump is requested
			auto highest_card = *max_element( center_cards.begin(), center_cards.end(), cmp );
			auto my_highest_card = *max_element( player_cards.begin(), player_cards.end(), cmp );
			if ( cmp( highest_card, my_highest_card ) )
			{
				// we can play higher, we must do it
				for ( auto&& c: player_cards )
				{
					if ( cmp( c, highest_card ) )
					{
						player_cards.erase( c );
					}
				}
			}
		}
	}
	else if ( player_cards.contains( trump ) )
	{
		// we don't have the requested suit, but we have trump
		auto highest_card = *max_element( center_cards.begin(), center_cards.end(), cmp );
		if ( center_cards.size() < 2 || highest_card != center_cards[center_cards.size()-2] )
		{
			// we don't hold, we must play trump
			player_cards.keep_only( trump );
			auto my_highest_card = *max_element( player_cards.begin(), player_cards.end(), cmp );
			if ( cmp( highest_card, my_highest_card ) )
			{
				// we can play higher, we must do it
				for ( auto&& c: player_cards )
				{
					if ( cmp( c, highest_card ) )
					{
						player_cards.erase( c );
					}
				}
			}
		}
	}
	else     // we have neither the requested suit, nor trump, we can play whatever
	{
	}

	return player_cards;
}

} // namespace <anonymous>

template<typename P>
std::array< int, 2 > Game<P>::playGame( int max_score )
{
	// take a brand new card deck and shuffle it
	CardSet cards( true );
	CardList deck( cards.begin(), cards.end() );
	shuffle( deck.begin(), deck.end(), m_rand );

	array<int, 2> score = {0, 0};
	for ( auto&& p: m_players ) p.on_game_started();

	// play all rounds
	PlayerId round_starter = SOUTH;
	while ( score[0] < max_score && score[1] < max_score )
	{
		{
			// cut the deck
			int cut = uniform_int_distribution<int>( 0, 30 )( m_rand );
			CardList cut_deck( deck.begin()+cut, deck.end() );
			cut_deck.push_back( deck.begin(), deck.begin()+cut );
			deck = move( cut_deck );
		}

		// deal the cards
		array<CardSet, 4> hands;
		for ( auto&& n_card:
					{
						3, 2, 3
					} )
		{
			for ( auto&& player: view::iota( 0, 4 ) )
			{
				for ( int card_id = 0; card_id < n_card; ++card_id )
				{
					hands[( player+round_starter )%4].insert( deck.back() );
					deck.pop_back();
				}
			}
		}

		Auction auction = runAuctions( round_starter, hands, score );

		array<CardList, 2> tricks = playRound( auction, round_starter, hands, score );

		// next round starter
		round_starter = PlayerId( ( round_starter+1 )%4 );

		deck.assign( tricks[0].begin(), tricks[0].end() );
		deck.push_back( tricks[1].begin(), tricks[1].end() );

	} // end round

	for ( auto&& p: m_players ) p.on_game_played( score );

	return score;
}

template<typename P>
Auction Game<P>::runAuctions( PlayerId starter, array<CardSet, 4> hands, array<int, 2> score )
{
	for ( auto&& pid : view::iota( 0,4 ) ) m_players[pid].on_auctions_started( score, hands[pid], starter );

	Auction auction
	{
		{0, Card::HEARTS},
		PlayerId( ( starter+3 )%4 )
	};

	for ( PlayerId player = starter; player != auction.taker; player = PlayerId( ( player+1 )%4 ) )
	{

		for ( auto&& p: m_players ) p.on_bid_started( auction, player );

		Bid bid = m_players[player].do_bid( auction );
		if ( bid.value > auction.value )
		{
			static_cast<Bid&>( auction ) = bid;
			auction.taker = player;
		}

		for ( auto&& p: m_players ) p.on_bid_done( bid, auction );

	}

	for ( auto&& p: m_players ) p.on_auctions_done( auction );

	return auction;
}


template<typename P>
array<CardList, 2> Game<P>::playRound( Auction auction, PlayerId starter, array<CardSet, 4> hands, array<int, 2>& game_score )
{
	// play all tricks
	array<CardList, 2> tricks;
	array<int, 2> round_score = {0, 0};
	PlayerId trick_starter = starter;
	for ( int _: view::iota( 0,8 ) )
	{
		( void )_; // silence unused warning

		TrickInfo trick = playTrick( auction, hands, trick_starter, round_score );

		// the next trick starter is the one that won this one
		trick_starter = trick.winner;

		tricks[trick.winner%2].push_back( trick.cards.begin(), trick.cards.end() );

	} // end trick

	int winner = ( auction.taker+1 )%2;
	if ( round_score[auction.taker%2] >= Bid::VALUES[auction.value] && round_score[auction.taker%2] > round_score[( auction.taker+1 )%2] )
	{
		winner = auction.taker%2;
	}

	// increase the score of the team that won its bid
	game_score[winner%2] += Bid::VALUES[auction.value];

	for ( auto&& p: m_players ) p.on_round_played( tricks, round_score, winner, game_score );

	return tricks;
}

template<typename P>
TrickInfo Game<P>::playTrick( Auction auction, array<CardSet, 4>& hands, PlayerId starter, array<int, 2>& round_score )
{
	for ( auto&& p: m_players ) p.on_trick_started( round_score, starter );

	CardLess card_cmp( auction.trump );

	// play all turns
	PlayerId winner = starter;
	CardList trick;
	for ( int turn_id : view::iota( 0,4 ) )
	{
		PlayerId player = PlayerId( ( starter+turn_id )%4 );

		playTurn( auction, hands, trick, player );

		// detect the card winning the trick
		if ( card_cmp( trick[( winner-starter+4 )%4], trick[turn_id] ) )
		{
			winner = player;
		}

	} // turn end

	// collect the trick
	round_score[winner%2] = accumulate( trick.begin(), trick.end(),
																			round_score[winner%2], [auction]( int s, Card c )
	{
		if ( c.suit() == auction.trump ) return s + c.value().trump_points();
		else return s + c.value().points();
	} );

	// 10 de der
	if ( hands[0].empty() ) round_score[winner%2] += 10;

	for ( auto&& p: m_players ) p.on_trick_played( trick, winner, round_score );

	return {trick, winner};
}

template<typename P>
Card Game<P>::playTurn( Auction auction, array<CardSet, 4>& hands, CardList& trick, PlayerId player )
{
	array<int, 4> hands_size { hands[0].size(), hands[1].size(), hands[2].size(), hands[3].size() };
	for ( auto&& pid: view::iota( 0, 4 ) ) m_players[pid].on_turn_started( hands[pid], hands_size, trick, player );

	CardSet playable = compute_playable( hands[player], trick, auction.trump );

	Card played = m_players[player].play_turn( hands[player], hands_size, trick, playable );

	trick.push_back( played );
	hands[player].erase( played );
	--hands_size[player];

	for ( auto&& pid: view::iota( 0, 4 ) ) m_players[pid].on_turn_played( hands[pid], hands_size, trick );

	return played;
}

template class Game<DynamicPlayer>;

template class Game<RandomPlayer>;
