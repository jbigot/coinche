#pragma once

#include <algorithm>

#include "game.hpp"

#include "card.hpp"
#include "range.hpp"

using namespace std;

template <typename P>
void Game<P>::setup_game(int max_score, int max_rounds)
{
	m_max_score = max_score;
	m_max_rounds = max_rounds;

	m_game_score = {0, 0};
	m_rounds_played = 0;
	m_round_starter = SOUTH;

	// take a brand new card deck and shuffle it
	CardSet cards(true);
	m_deck.assign(cards.begin(), cards.end());
	shuffle(m_deck.begin(), m_deck.end(), m_rand);
}
template <typename P>
void Game<P>::setup_round()
{
	m_contract = Contract{{0, Card::HEARTS}, m_round_starter-1};
    
	// cut the deck
	int cut = uniform_int_distribution<int>(2, 30)(m_rand);
	CardList cut_deck(m_deck.begin() + cut, m_deck.end());
	cut_deck.push_back(m_deck.begin(), m_deck.begin() + cut);
	m_deck = move(cut_deck);

	// deal the cards
	array<CardSet, 4> hands;
	for (auto&& n_card: {3, 2, 3}) {
		for (auto&& player: view::iota(0, 4)) {
			for (int card_id = 0; card_id < n_card; ++card_id) {
				hands[(m_round_starter + player).id()].insert(m_deck.back());
				m_deck.pop_back();
			}
		}
	}
}

template <typename P>
std::array<int, 2> Game<P>::play_game(int max_score, int max_rounds)
{
	setup_game(max_score, max_rounds);

	for (auto&& p: m_players)
		p.on_game_started();

	// play all rounds
	while ((max_score < 0 || (m_game_score[0] < max_score && m_game_score[1] < max_score))
			&& (max_rounds < 0 || m_rounds_played < max_rounds)) {

		setup_round();

		run_auctions(m_round_starter, m_hands, m_game_score);

		if (m_contract.value > 0) {
			m_tricks = play_round(m_contract, m_round_starter, m_hands, m_game_score);
			m_deck.assign(m_tricks[0].begin(), m_tricks[0].end());
			m_deck.push_back(m_tricks[1].begin(), m_tricks[1].end());
		} else {
			m_deck.clear();
			for (auto&& pid: view::iota(0, 4)) {
				m_deck.push_back(m_hands[pid].begin(), m_hands[pid].end());
			}
		}
		// next round starter
		++m_round_starter;

		++m_rounds_played;

	} // end round

	for (auto&& p: m_players)
		p.on_game_played(m_game_score);

	return m_game_score;
}

template <typename P>
Contract Game<P>::run_auctions(PlayerId starter, array<CardSet, 4> hands, array<int, 2> score)
{
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_auctions_started(score, hands[pid], starter);

	for (PlayerId player = starter; player != m_contract.taker && m_contract.value < (Contract::VALUES.size() - 1);
			++player) {

		for (auto&& p: m_players)
			p.on_bid_started(m_contract, player);

		Bid bid = m_players[player.id()].do_bid(m_contract);
		if (bid.value > m_contract.value) {
			static_cast<Bid&>(m_contract) = bid;
			m_contract.taker = player;
		}

		for (auto&& p: m_players)
			p.on_bid_done(bid, m_contract);
	}

	for (auto&& p: m_players)
		p.on_auctions_done(m_contract);

	return m_contract;
}


template <typename P>
array<CardList, 2> Game<P>::play_round(Contract auction, PlayerId starter, array<CardSet, 4> hands,
		array<int, 2>& game_score)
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
