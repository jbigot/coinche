#pragma once

#include <algorithm>

#include "game.hpp"

#include "card.hpp"
#include "player.hpp"
#include "range.hpp"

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

	for (auto&& player: PlayerId::ALL) {
		m_hands[player.id()].clear();
		for (int card_id = 0; card_id < 8; ++card_id) {
			m_hands[player.id()].insert(deck.back());
			deck.pop_back();
		}
	}
	m_contract = Contract{{0, Card::HEARTS}, PlayerId()};
	m_round_points = {0, 0};
	m_tricks = {CardList(), CardList()};
	m_trick_starter = m_round_starter;

	++m_round_starter;
}

inline void GameEngine::do_bid(Bid bid)
{
	if (bid.value > m_contract.value) {
		static_cast<Bid&>(m_contract) = bid;
		m_contract.taker = m_player;
	}
}

inline void GameEngine::setup_trick()
{
	m_trick.clear();
	m_player = m_trick_starter;
	m_playable = playable_set(m_hands[m_player.id()], m_trick, m_contract.trump);
}

inline void GameEngine::do_play(Card played)
{
	m_trick.push_back(played);
	m_hands[m_player.id()].erase(played);
}

inline void GameEngine::close_turn()
{
	++m_player;
	// nobody plays into a full trick: it has to be closed first
	m_playable = m_trick.size() < PlayerId::ALL.size()
			? playable_set(m_hands[m_player.id()], m_trick, m_contract.trump)
			: CardSet();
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
			std::accumulate(m_trick.begin(), m_trick.end(), 0, [this](int s, Card c) {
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
inline std::array<int, 2> Game<P>::play_game(int max_score, int max_rounds)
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
inline void Game<P>::run_auctions()
{
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_auctions_started(m_game_score, m_hands[pid], m_trick_starter);

	// the first player to lead is also the first to bid; the auction ends after 3 passes
	// following a bid, after 4 if nobody bids, or on the highest bid
	int passes = 0;
	for (m_player = m_trick_starter;
			passes < (m_contract.value > 0 ? 3 : 4) && m_contract.value < (Contract::VALUES.size() - 1);
			++m_player) {

		for (auto&& p: m_players)
			p.on_bid_started(m_contract, m_player);

		Bid bid = m_players[m_player.id()].do_bid(m_contract);
		auto const previous = m_contract.value;
		do_bid(bid);
		passes = m_contract.value > previous ? 0 : passes + 1;

		for (auto&& p: m_players)
			p.on_bid_done(bid, m_contract);
	}

	for (auto&& p: m_players)
		p.on_auctions_done(m_contract);
}

template <class P>
inline void Game<P>::play_round()
{
	// play all tricks
	for (int _: view::iota(0, 8)) {
		(void)_; // silence unused warning

		play_trick();
	}

	Team winner = m_contract.taker.team() + 1;
	if (m_round_points[m_contract.taker.team().id()] >= Bid::VALUES[m_contract.value]) {
		winner = m_contract.taker.team();
	}

	// increase the score of the team that won its bid
	m_game_score[winner.id()] += Bid::VALUES[m_contract.value];

	++m_rounds_played;

	for (auto&& p: m_players)
		p.on_round_played(m_tricks, m_round_points, winner, m_game_score);
}

template <typename P>
inline void Game<P>::play_trick()
{
	setup_trick();

	for (auto&& p: m_players)
		p.on_trick_started(m_round_points, m_trick_starter);

	// play all turns
	for (int _: view::iota(0, 4)) {
		(void)_;
		play_turn();
	}

	CardList const trick = m_trick; // close_trick clears it
	close_trick();

	for (auto&& p: m_players)
		p.on_trick_played(trick, m_trick_starter, m_round_points);
}

template <typename P>
inline void Game<P>::play_turn()
{
	std::array<int, 4> hands_size{m_hands[0].size(),
			m_hands[1].size(),
			m_hands[2].size(),
			m_hands[3].size()};
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_turn_started(m_hands[pid], hands_size, m_trick, m_player);

	CardSet const playable = m_playable;

	m_players[m_player.id()].on_your_turn_started(*this, hands_size, playable);

	do_play(m_players[m_player.id()].play_turn(*this, hands_size, playable));

	close_turn();

	--hands_size[m_player.id()];
	for (auto&& pid: view::iota(0, 4))
		m_players[pid].on_turn_played(m_hands[pid], hands_size, m_trick);
}
