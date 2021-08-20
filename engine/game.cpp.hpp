#pragma once

#include <algorithm>

#include "game.hpp"

#include "card.hpp"
#include "range.hpp"

using namespace std;

template <typename P>
std::array<int, 2> Game<P>::play_game(int max_score, int max_rounds)
{
	// take a brand new card deck and shuffle it
	CardSet cards(true);
	CardList deck(cards.begin(), cards.end());
	shuffle(deck.begin(), deck.end(), m_rand);

	array<int, 2> score = {0, 0};
	for (auto&& p: m_players)
		p.on_game_started();

	// play all rounds
	PlayerId round_starter = SOUTH;
	int round_id = 0;
	while ((max_score < 0 || (score[0] < max_score && score[1] < max_score))
			&& (max_rounds < 0 || round_id < max_rounds)) {
		{
			// cut the deck
			int cut = uniform_int_distribution<int>(2, 30)(m_rand);
			CardList cut_deck(deck.begin() + cut, deck.end());
			cut_deck.push_back(deck.begin(), deck.begin() + cut);
			deck = move(cut_deck);
		}

		// deal the cards
		array<CardSet, 4> hands;
		for (auto&& n_card: {3, 2, 3}) {
			for (auto&& player: view::iota(0, 4)) {
				for (int card_id = 0; card_id < n_card; ++card_id) {
					hands[(round_starter + player).id()].insert(deck.back());
					deck.pop_back();
				}
			}
		}

		Contract auction = run_auctions(round_starter, hands, score);

		if (auction.value > 0) {
			array<CardList, 2> tricks = play_round(auction, round_starter, hands, score);
			deck.assign(tricks[0].begin(), tricks[0].end());
			deck.push_back(tricks[1].begin(), tricks[1].end());
		} else {
			deck.clear();
			for (auto&& pid: view::iota(0, 4)) {
				deck.push_back(hands[pid].begin(), hands[pid].end());
			}
		}
		// next round starter
		++round_starter;

		++round_id;

	} // end round

	for (auto&& p: m_players)
		p.on_game_played(score);

	return score;
}

template <typename P>
Contract Game<P>::run_auctions(PlayerId starter, array<CardSet, 4> hands, array<int, 2> score)
{
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_auctions_started(score, hands[pid], starter);

	Contract auction{{0, Card::HEARTS}, starter - 1};

	for (PlayerId player = starter; player != auction.taker && auction.value < (Contract::VALUES.size() - 1); ++player) {

		for (auto&& p: m_players)
			p.on_bid_started(auction, player);

		Bid bid = m_players[player.id()].do_bid(auction);
		if (bid.value > auction.value) {
			static_cast<Bid&>(auction) = bid;
			auction.taker = player;
		}

		for (auto&& p: m_players)
			p.on_bid_done(bid, auction);
	}

	for (auto&& p: m_players)
		p.on_auctions_done(auction);

	return auction;
}


template <typename P>
array<CardList, 2> Game<P>::play_round(
		Contract auction, PlayerId starter, array<CardSet, 4> hands, array<int, 2>& game_score)
{
	// play all tricks
	array<CardList, 2> tricks;
	array<int, 2> round_score = {0, 0};
	PlayerId trick_starter = starter;
	for (int _: view::iota(0, 8)) {
		(void)_; // silence unused warning

		TrickInfo trick = play_trick(auction, hands, trick_starter, round_score);

		// the next trick starter is the one that won this one
		trick_starter = trick.winner;

		tricks[trick.winner.team().id()].push_back(trick.cards.begin(), trick.cards.end());

	} // end trick

	Team winner = auction.taker.team() + 1;
	if (round_score[auction.taker.team().id()] >= Bid::VALUES[auction.value]) {
		winner = auction.taker.team();
	}

	// increase the score of the team that won its bid
	game_score[winner.id()] += Bid::VALUES[auction.value];

	for (auto&& p: m_players)
		p.on_round_played(tricks, round_score, winner, game_score);

	return tricks;
}

template <typename P>
TrickInfo Game<P>::play_trick(Contract auction, array<CardSet, 4>& hands, PlayerId starter, array<int, 2>& round_score)
{
	for (auto&& p: m_players)
		p.on_trick_started(round_score, starter);

	CardLess card_cmp(auction.trump);

	// play all turns
	PlayerId winner = starter;
	CardList trick;
	for (int turn_id: view::iota(0, 4)) {
		PlayerId player = starter + turn_id;

		play_turn(auction.trump, hands, trick, player);

		// detect the card winning the trick
		if (card_cmp(trick[(winner.id() - starter.id() + 4) % 4], trick[turn_id])) {
			winner = player;
		}

	} // turn end

	// collect the trick
	round_score[winner.team().id()] =
			accumulate(trick.begin(), trick.end(), round_score[winner.team().id()], [auction](int s, Card c) {
				if (c.suit() == auction.trump)
					return s + c.value().trump_points();
				else
					return s + c.value().points();
			});

	// 10 de der
	if (hands[0].empty())
		round_score[winner.team().id()] += 10;

	for (auto&& p: m_players)
		p.on_trick_played(trick, winner, round_score);

	return {trick, winner};
}

template <typename P>
Card Game<P>::play_turn(const Suit trump, array<CardSet, 4>& hands, CardList& trick, const PlayerId player)
{
	array<int, 4> hands_size{hands[0].size(), hands[1].size(), hands[2].size(), hands[3].size()};
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_turn_started(hands[pid], hands_size, trick, player);

	CardSet playable = playable_set(hands[player.id()], trick, trump);

	m_players[player.id()].on_your_turn_started(hands[player.id()], hands_size, trick, playable);
	Card played = m_players[player.id()].play_turn(hands[player.id()], hands_size, trick, playable);

	trick.push_back(played);
	hands[player.id()].erase(played);
	--hands_size[player.id()];

	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_turn_played(hands[pid], hands_size, trick);

	return played;
}
