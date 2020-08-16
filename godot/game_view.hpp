#pragma once

// std
#include <array>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

// godot
#include <Godot.hpp>
#include <Node.hpp>

// coinche
#include <dynamic_player.hpp>
#include <game.hpp>

using namespace godot;
using namespace std;

class GameView: public Node
{
	GODOT_CLASS(GameView, Node)

  public:
	enum class Status { stopped, game, auctions, bid, round, trick, turn };

  private:
	struct GodotPlayer;

	friend struct GodotPlayer;


	Status m_game_status = Status::stopped;

	array<int, 2> m_game_score;

	int m_round_starter;

	array<int, 2> m_round_score;

	Array m_hand;

	array<int, 4> m_nb_cards;

	int m_current_player;

	int m_taker;

	int m_bid;

	int m_trump;

	int m_trick_starter;

	Array m_trick;

	Array m_playable;

	Array m_round_tricks;

	int m_round_winners;


	PlayerId m_id;

	vector<function<void()>> m_signals;

	Bid m_requested_bid;

	Card m_requested_play;

	Game<DynamicPlayer> m_local_game;

	thread m_local_game_thread;

	mutable mutex m_mutex;

	condition_variable m_condition;

  public:
	static void _register_methods();

	/* signals

	signal game_started()

	signal auctions_started(hand: Array, round_starter: int)

	signal bid_started(current_player: int)

	signal bid_done(taker: int, bid: int, trump: int)

	signal auctions_done()

	signal trick_started(trick_starter: int)

	signal turn_started(current_player: int)

	signal turn_played(hand: Array, nb_cards: Array, trick: Array)

	signal trick_played(trick: Array, winning_player: int, round_score: Array)

	signal round_played(round_tricks: Array, round_winners: int, game_score:
	Array)

	signal game_played()

	*/

	// godot accessible functions

	void _init();

	void _process(float);

	Array available_player_types() const;

	void start_local_game(String, String, String);

	/** Make a bid (if its our turn)
	 */
	void do_bid(int, int);

	/** play a card (if its our turn)
	 */
	void do_play(int, int);

	/** Find out
	 */
	int game_status() const;

	/** Find out
	 */
	int game_score(int) const;

	/** Find out
	 */
	int round_score(int) const;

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
	int bid() const;

	/** Find out
	 */
	int trump() const;

	/** Find out
	 */
	int taker() const;

	/** Find out
	 */
	int current_player() const;

	/** Find out
	 */
	int trick_starter() const;

	/** Find out
	 */
	Array trick() const;

	/** Find out
	 */
	Array round_tricks() const;

	/** Find out
	 */
	int round_winners() const;
};
