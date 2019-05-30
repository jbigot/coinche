#pragma once

#include <Godot.hpp>
#include <Node.hpp>

#include "player.h"

using namespace godot;
using namespace std;

class LocalGame;

class GameView:
	public Node
{
	GODOT_CLASS( GameView, Node )

public:
	static void _register_methods();

	/* signals

	signal game_started()

	signal auctions_started(starting_player: int, cards: Array)

	signal bid_done(player: int, value: int, suit: int)

	signal auctions_done(winning_player: int, value: int, suit: int)

	signal trick_started(cards: Array, starting_player: Array)

	signal turn_played(player: int, trick: Array)

	signal trick_played(trick: Array, winning_player: Array, round_score: Array)

	signal round_played(tricks: Array, round_score: Array, winning_team: int, game_score: Array)

	signal game_played(game_score: Array)

	*/

	// godot accessible functions

	void _init();

	void _process( float );

	/** Join a game that we want to watch and play
	 */
	void join( LocalGame* );

	/** Make a bid (if its our turn)
	 */
	void bid( int, int );

	/** play a card (if its our turn)
	 */
	void play( int, int );

	/** Find out who is the first player in the current round
	 */
	int round_starter() const;

	/** Find out
	 */
	Array hand() const;

	/** Find out
	 */
	bool auctions_in_progress() const;

	/** Find out
	 */
	int current_bidder() const;

	/** Find out
	 */
	int bid_value() const;

	/** Find out
	 */
	int bid_trump() const;

	/** Find out
	 */
	int bid_bidder() const;

	/** Find out
	 */
	bool play_in_progress() const;

	/** Find out
	 */
	int trick_starter() const;

	/** Find out
	 */
	int current_player() const;

	/** Find out
	 */
	Array trick() const;

	/** Find out
	 */
	Array round_score() const;

	/** Find out
	 */
	Array game_score() const;

};
