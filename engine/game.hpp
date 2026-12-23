/** \file
 * Running a full game: dealing, auctions, then tricks, with the players told at each step.
 */
#pragma once

#include <array>
#include <random>

#include "dynamic_player.hpp"
#include "game_info.hpp"
#include "game_round.hpp"

/** A GameRound with dealing, and the steps Game advances it with
 *
 * The step functions are public so that players can replay a round on a copy (MonteCarloPlayer,
 * EvalPlayer): set the GameRound part from the state, then do_play(), close_turn(), and
 * close_trick() then setup_trick() once the trick is full.
 */
class GameEngine: public GameRound
{
protected:
	std::mt19937 m_rand;

public:
	GameEngine(): m_rand(std::mt19937(std::random_device()())) {}

	/// Resets the game score and the seat that deals first
	inline void setup_game();

	/** Sets a round up, mostly deals the cards
	 */
	inline void setup_round();

	/// Applies a bid of the player to move: it becomes the contract if higher
	inline void do_bid(Bid);

	/// Starts a trick: the trick starter moves first
	inline void setup_trick();

	/// Passes the turn to the next player and computes their playable cards
	inline void close_turn();

	/// Plays a card for the player to move, without checking it is playable
	inline void do_play(Card played);

	/// Gives the full trick to its winner's team, who starts the next one
	inline void close_trick();
};

/** A game between four players of type P (DynamicPlayer: chosen per seat at run time)
 *
 * Its member functions are defined in game.cpp.hpp, which the code that instantiates a Game
 * includes.
 */
template <typename P = DynamicPlayer>
class Game: public GameEngine
{
	std::array<P, 4> m_players = {SOUTH, EAST, NORTH, WEST};

public:
	/// The player at a seat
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

	/** Plays a turn (one card for one player)
	 */
	inline void play_turn();
};

extern template class Game<DynamicPlayer>;
