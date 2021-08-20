#pragma once

#include "game_info.hpp"
#include "hand_sharing.hpp"

class GameRound;

class MinimaxPlayer: public HandSharing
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

public:
	MinimaxPlayer(PlayerId id, GameRound& shared_state): HandSharing(id, shared_state) {}

	Bid do_bid(Contract auction);

	void on_auctions_done(Contract contract) { m_contract = contract; }

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet playable);

	/** Evaluates the points each player should make in a perfect play
	 * \param range a.k.a alpha_beta, the minimum score we're interested in
	 * \return the result to expect or {0,0} in case of alpha_beta pruning
	 */
	static PlayResult evaluate(const GameRound& game, int depth, std::array<int, 2> range);
};
