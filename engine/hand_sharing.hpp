#pragma once

#include <array>

#include "game_round.hpp"
#include "player.hpp"

class HandSharing: public Player
{
protected:
	PlayerId m_id;
	
	GameRound& m_state;

public:
	HandSharing(PlayerId id, GameRound& shared_state): Player(id), m_id(id), m_state(shared_state) {}

	void on_auctions_started(std::array<int, 2>, CardSet my_hand, PlayerId) { m_state.hands()[m_id.id()] = my_hand; }

	void on_turn_started(CardSet my_hand, std::array<int, 4>, CardList, PlayerId) { m_state.hands()[m_id.id()] = my_hand; }

	void on_turn_played(CardSet my_hand, std::array<int, 4>, CardList) {m_state.hands()[m_id.id()] = my_hand; }
};
