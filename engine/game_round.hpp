#pragma once

#include <random>

#include "game_info.hpp"

/** Computes the subset of card that can legally be played in a hand
 * \param hand the hand to study
 * \param played the cards already played in game
 * \param trump the trump suit
 */
CardSet playable_set(CardSet hand, CardList played, Suit trump);

/** Identifies the rank of the winning card in a trick
 * \param trick the trick in which to look
 * \param trump the trump suit of the game
 * \return the rank of the card winning the trick
 */
int winning_card(CardList trick, Suit trump);

/** Computes the total number of points in a trick
 * \param trick the trick to evaluate
 * \param trump the trump suit of the game
 * \return the total number of points in the trick
 */
int count_points(CardList trick, Suit trump);

class GameRound
{
public:
	static constexpr int NB_TRICKS = NB_CARDS / PlayerId::ALL.size();

protected:
	std::array<int, 2> m_game_score = {0, 0};

	int m_rounds_played = 0;

	PlayerId m_round_starter;

	std::array<CardSet, 4> m_hands;

	Contract m_contract;

	std::array<int, 2> m_round_points;

	std::array<CardList, 2> m_tricks;

	PlayerId m_trick_starter;

	CardList m_trick;

	PlayerId m_player;

	CardSet m_playable;

public:
	GameRound() = default;

	GameRound(Contract contract, PlayerId trick_starter, std::array<CardSet, 4> hands, CardList trick = CardList(),
			std::array<int, 2> points = {0, 0});

	const std::array<CardSet, 4>& hands() const { return m_hands; }

	std::array<CardSet, 4>& hands() { return m_hands; }

	const Contract& contract() const { return m_contract; }

	const CardList& trick() const { return m_trick; }

	std::array<CardList, 2> const& tricks() const { return m_tricks; }

	PlayerId trick_starter() const { return m_trick_starter; }

	CardSet playable() const { return m_playable; }

	PlayerId player() const { return m_player; }

	const std::array<int, 2>& points() const { return m_round_points; }

	bool finished() const { return playable().empty(); }

	GameRound& hands(std::array<CardSet, 4> hands)
	{
		m_hands = hands;
		return *this;
	}

	GameRound& contract(Contract contract)
	{
		m_contract = contract;
		return *this;
	}

	GameRound& trick(CardList trick)
	{
		m_trick = trick;
		return *this;
	}

	GameRound& hand_starter(PlayerId trick_starter)
	{
		m_trick_starter = trick_starter;
		return *this;
	}

	GameRound& points(std::array<int, 2> points)
	{
		m_round_points = points;
		return *this;
	}

	GameRound& play_turn(Card play);

private:
	void close_turn();

	void close_trick();
};

;
