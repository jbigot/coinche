#pragma once

#include <array>
#include <random>

#include "dynamic_player.hpp"
#include "game_info.hpp"
#include "game_round.hpp"

class GameEngine: public GameRound
{
protected:
	std::mt19937 m_rand;

public:
	GameEngine(): m_rand(std::mt19937(std::random_device()())) {}

	inline void setup_game();

    /** Sets a round up, mostly deals the cards
     */
	inline void setup_round();

	inline void do_bid(Bid);
    
	inline void setup_trick();

	inline void close_turn();

	inline void do_play(Card played );
    
	inline void close_trick();


};

template <typename P = DynamicPlayer>
class Game: public GameEngine
{
	std::array<P, 4> m_players = {SOUTH, EAST, NORTH, WEST};

public:
	P& player(PlayerId id) { return m_players[id.id()]; }

	const P& player(PlayerId id) const { return m_players[id.id()]; }

	/** Run a full game, until either max_score is reached or max_rounds are played
	 */
	std::array<int, 2> play_game(int max_score = 1500, int max_rounds = -1);

	/** Run a round of auctions to select the contract
	 */
	inline void run_auctions();

	/** Plays a full round (all cards)
	 */
	inline void play_round();

	/** Plays a trick (one card for each player)
	 */
	inline void play_trick();

	/** Plays a trick (one card for one player)
	 */
	inline void play_turn();
};

extern template class Game<DynamicPlayer>;
