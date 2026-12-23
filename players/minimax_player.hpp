#pragma once

#include "game_info.hpp"
#include "player.hpp"
#include "random_player.hpp"

class GameRound;

class MinimaxPlayer: public Player
{
public:
	class PlayResult
	{
		Card m_card;

		std::array<int, 2> m_score;

	public:
		PlayResult(Card card, std::array<int, 2> score): m_card{card}, m_score{score} {}

		Card card() const { return m_card; }

		std::array<int, 2> score() const { return m_score; }
	};

private:
	Contract m_contract;

	RandomPlayer m_bidder;

public:
	MinimaxPlayer(PlayerId id): Player(id), m_bidder(id) {}

	void on_auctions_started(std::array<int, 2> score, CardSet hand, PlayerId starter)
	{
		m_bidder.on_auctions_started(score, hand, starter);
	}

	Bid do_bid(Contract auction) { return m_bidder.do_bid(auction); }

	void on_auctions_done(Contract contract) { m_contract = contract; }

	Card play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable);

	/** Evaluates the points each player should make in a perfect play
	 * \param range a.k.a alpha_beta, the minimum score we're interested in
	 * \return the result to expect or {0,0} in case of alpha_beta pruning
	 */
	static PlayResult evaluate(const GameRound& game, int depth, std::array<int, 2> range);
};
