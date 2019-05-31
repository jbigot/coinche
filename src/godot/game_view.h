#pragma once

//std
#include <array>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

//godot
#include <Godot.hpp>
#include <Node.hpp>

//coinche
#include <game.h>
#include <dynamic_player.h>

using namespace godot;
using namespace std;

class GameView:
	public Node
{
	GODOT_CLASS(GameView, Node)

	struct GodotPlayer;

	friend struct GodotPlayer;


	Array m_game_score;

	bool m_auctions_in_progress = false;

	bool m_play_in_progress = false;

	int m_round_starter;

	Array m_round_score;

	Array m_hand;

	Array m_playable;

	array<int, 4> m_nb_cards;

	int m_current_player;

	int m_taker;

	int m_bid;

	int m_trump;

	int m_trick_starter;

	Array m_trick;


	PlayerId m_id;

	vector<function<void()>> m_signals;

	Bid m_requested_bid;

	Card m_requested_play;

	Game<DynamicPlayer> m_local_game;

	thread m_local_game_thread;

	mutable mutex m_mutex;

	mutable condition_variable m_condition;
	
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

	void _process(float);

	Array available_player_types() const;

	void start_local_game(String, String, String);

	/** Make a bid (if its our turn)
	 */
	void bid(int, int);

	/** play a card (if its our turn)
	 */
	void play(int, int);

	/** Find out who is the first player in the current round
	 */
	int round_starter() const;

	/** Find out
	 */
	Array hand() const;

	/** Find out
	 */
	int nb_cards(int) const;

	/** Find out
	 */
	bool auctions_in_progress() const;

	/** Find out
	 */
	int current_bidder() const;

	/** Find out
	 */
	int auction_value() const;

	/** Find out
	 */
	int auction_trump() const;

	/** Find out
	 */
	int auction_bidder() const;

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
// kate: indent-mode cstyle; indent-width 2; replace-tabs off; tab-width 2; 
