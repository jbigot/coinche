#include <algorithm>
#include <numeric>

#include "range.hpp"

#include "game_round.hpp"

using namespace std;

CardSet playable_set(CardSet hand, CardList played, Suit trump)
{
	// if we are playing first, we can play anything
	if (played.empty()) {
		return hand;
	}

	Suit requested_suit = played[0].suit();
	CardLess cmp(trump);

	if (hand.contains(requested_suit)) {
		// if we have suit, we must follow
		hand.keep_only(requested_suit);
		if (requested_suit == trump) {
			// trump is requested
			auto highest_card = *max_element(played.begin(), played.end(), cmp);
			auto my_highest_card = *max_element(hand.begin(), hand.end(), cmp);
			if (cmp(highest_card, my_highest_card)) {
				// we can play higher, we must do it
				for (auto&& c: hand) {
					if (cmp(c, highest_card)) {
						hand.erase(c);
					}
				}
			}
		}
	} else if (hand.contains(trump)) {
		// we don't have the requested suit, but we have trump
		auto highest_card = *max_element(played.begin(), played.end(), cmp);
		if (played.size() < 2 || highest_card != played[played.size() - 2]) {
			// we don't hold, we must play trump
			hand.keep_only(trump);
			auto my_highest_card = *max_element(hand.begin(), hand.end(), cmp);
			if (cmp(highest_card, my_highest_card)) {
				// we can play higher, we must do it
				for (auto&& c: hand) {
					if (cmp(c, highest_card)) {
						hand.erase(c);
					}
				}
			}
		}
	} else // we have neither the requested suit, nor trump, we can play
	       // whatever
	{
	}

	return hand;
}

int winning_card(CardList trick, Suit trump)
{
	CardLess card_cmp(trump);
	int winning_rank = 0;
	for (int card_rank: view::iota(0u, trick.size())) {
		// detect the card winning the trick
		if (card_cmp(trick[winning_rank], trick[card_rank])) {
			winning_rank = card_rank;
		}
	}
	return winning_rank;
}

int count_points(CardList trick, Suit trump)
{
	return accumulate(trick.begin(), trick.end(), 0, [trump](int s, Card c) {
		if (c.suit() == trump)
			return s + c.value().trump_points();
		else
			return s + c.value().points();
	});
}

GameRound::GameRound(Contract contract, PlayerId trick_starter, std::array<CardSet, 4> hands, CardList trick,
		array<int, 2> points)
		: m_hands{hands}
		, m_contract{contract}
		, m_round_points{points}
		, m_trick_starter{trick_starter}
		, m_trick{trick}
		, m_player{trick_starter + trick.size()}
		, m_playable{playable_set(hands[m_player.id()], trick, contract.trump)}
{}

GameRound& GameRound::play_turn(Card play)
{
	m_hands[m_player.id()].erase(play);
	m_trick.push_back(play);
	close_turn();
	return *this;
}

void GameRound::close_turn()
{
	if (m_trick.size() >= 4) {
		close_trick();
	}

	m_player = m_trick_starter + m_trick.size();
	m_playable = playable_set(m_hands[m_player.id()], m_trick, m_contract.trump);
}

void GameRound::close_trick()
{
	CardLess card_cmp(m_contract.trump);

	m_trick_starter = m_trick_starter + winning_card(m_trick, m_contract.trump);

	// collect the trick
	m_round_points[m_trick_starter.team().id()] += count_points(m_trick, m_contract.trump);
	m_tricks[m_trick_starter.team().id()].push_back(m_trick.begin(), m_trick.end());
	m_trick.clear();

	if (m_hands[0].empty()) {
		// 10 de der
		m_round_points[m_trick_starter.team().id()] += 10;
	}
}

