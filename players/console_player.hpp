#pragma once

#include "card.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "player.hpp"

class ConsolePlayer: public Player
{
	PlayerId m_id;

	std::vector<Card> select_in_hand(CardSet, CardSet);

public:
	ConsolePlayer(PlayerId id): Player(id), m_id(id) {}
	Bid do_bid(Contract);

	Card play_turn(GameRound const&, std::array<int, 4>, CardSet);
};
