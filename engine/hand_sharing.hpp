#pragma once

#include <array>

#include "player.hpp"

class HandSharing: public Player
{
protected:
	PlayerId m_id;

	std::array<CardSet, 4>& m_hands;

public:
	HandSharing(PlayerId id, std::array<CardSet, 4>& shared_hands): Player(id), m_id(id), m_hands(shared_hands) {}

	void on_auctions_started(std::array<int, 2>, CardSet my_hand, PlayerId) { m_hands[m_id.id()] = my_hand; }

	void on_turn_started(CardSet my_hand, std::array<int, 4>, CardList, PlayerId) { m_hands[m_id.id()] = my_hand; }

	void on_turn_played(CardSet my_hand, std::array<int, 4>, CardList) { m_hands[m_id.id()] = my_hand; }
};
