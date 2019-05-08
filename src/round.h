#pragma once

#include <array>
#include <set>

#include "card.h"
#include "deck.h"
#include "player.h"
#include "view.h"

class Round
{
	Suit m_trump;
	
	Player m_starting_player;
	
	std::array<Deck, 4> m_player_cards;
	
public:
	Round( Suit trump, Player starting_player, Deck&& deck );
	
	Suit trump() const;
	
	Player starting_player() const;
	
	const std::array<Deck, 4>& player_cards() const { return m_player_cards; }
	
};
