#pragma once

#include <algorithm>

#include "game.hpp"

#include "card.hpp"
#include "range.hpp"

using namespace std;

inline void GameEngine::setup_game()
{
	m_game_score = {0, 0};
	m_rounds_played = 0;
	m_round_starter = SOUTH - 1;
}

inline void GameEngine::setup_round()
{
	// deal the cards
	CardSet cards(true);
	CardList deck(cards.begin(), cards.end());
	shuffle(deck.begin(), deck.end(), m_rand);
	for (auto&& player: view::iota(0, 4)) {
		m_hands[player].clear();
		for (int card_id = 0; card_id < 8; ++card_id) {
			m_hands[player].insert(deck.back());
			deck.pop_back();
		}
	}
	m_contract = Contract{{0, Card::HEARTS}, m_round_starter - 1};
	m_round_points = {0, 0};
	m_tricks = {CardList(), CardList()};
	m_trick_starter = m_round_starter;

	++m_round_starter;
	++m_rounds_played;
}

inline void GameEngine::close_trick()
{
	CardLess card_cmp(m_contract.trump);

	// detect the card winning the trick
	int winning_card = 0;
	for (int turn_id: view::iota(1, 4)) {
		if (card_cmp(m_trick[winning_card], m_trick[turn_id])) {
			winning_card = turn_id;
		}
	}
	// the next trick starter is the one that won this one
	m_trick_starter = m_trick_starter + winning_card;

	// collect the trick
	m_round_points[m_trick_starter.team().id()] +=
			accumulate(m_trick.begin(), m_trick.end(), m_round_points[m_trick_starter.team().id()], [this](int s, Card c) {
				if (c.suit() == m_contract.trump)
					return s + c.value().trump_points();
				else
					return s + c.value().points();
			});
	m_tricks[m_trick_starter.team().id()].push_back(m_trick.begin(), m_trick.end());
    m_trick.clear();

	// 10 de der
	if (m_hands[0].empty())
		m_round_points[m_trick_starter.team().id()] += 10;

}

template <typename P>
std::array<int, 2> Game<P>::play_game(int max_score, int max_rounds)
{
	setup_game();

	for (auto&& p: m_players)
		p.on_game_started();

	// play all rounds
	while ((max_score < 0 || (m_game_score[0] < max_score && m_game_score[1] < max_score))
			&& (max_rounds < 0 || m_rounds_played < max_rounds)) {

		setup_round();

		run_auctions();

		if (m_contract.value > 0) {
			play_round();
		}

	} // end round

	for (auto&& p: m_players)
		p.on_game_played(m_game_score);

	return m_game_score;
}

template <typename P>
void Game<P>::run_auctions()
{
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_auctions_started(m_game_score, m_hands[pid], m_round_starter);

	for (PlayerId player = m_round_starter;
			player != m_contract.taker && m_contract.value < (Contract::VALUES.size() - 1);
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
}

template <class P>
std::array<CardList, 2> Game<P>::play_round()
{
	// play all tricks
	for (int _: view::iota(0, 8)) {
		(void)_; // silence unused warning

		TrickInfo trick = play_trick();

	} // end trick

	Team winner = m_contract.taker.team() + 1;
	if (m_round_points[m_contract.taker.team().id()] >= Bid::VALUES[m_contract.value]) {
		winner = m_contract.taker.team();
	}

	// increase the score of the team that won its bid
	m_game_score[winner.id()] += Bid::VALUES[m_contract.value];

	for (auto&& p: m_players)
		p.on_round_played(m_tricks, m_round_points, winner, m_game_score);

	return m_tricks;
}

template <typename P>
TrickInfo Game<P>::play_trick()
{
	for (auto&& p: m_players)
		p.on_trick_started(m_round_points, m_trick_starter);


	// play all turns
	m_trick.clear();
	for (int turn_id: view::iota(0, 4)) {
		PlayerId player = m_trick_starter + turn_id;

		play_turn(m_contract.trump, m_hands, m_trick, player);
	} // turn end

	close_trick();

	for (auto&& p: m_players)
		p.on_trick_played(m_trick, m_trick_starter, m_round_points);

	return {m_trick, m_trick_starter};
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
