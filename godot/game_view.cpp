// std
#include <functional>
#include <string>
#include <unordered_map>

#include <player.hpp>
#include <random_player.hpp>

#include "game_view.hpp"

using namespace godot;
using namespace std;

namespace {

unordered_map<string, function<void(DynamicPlayer&)>> player_factories()
{
	unordered_map<string, function<void(DynamicPlayer&)>> result;
	result["random"] = [](DynamicPlayer& p) { p.init<RandomPlayer>(); };
	return result;
}

const unordered_map<string, function<void(DynamicPlayer&)>> g_player_factories = player_factories();

Array to_godot(CardSet cards)
{
	Array result;
	for (auto&& c: cards) {
		result.append(Array::make(c.value().id(), c.suit().id()));
	}
	return result;
}

Array to_godot(CardList cards)
{
	Array result;
	for (auto&& c: cards) {
		result.append(Array::make(c.value().id(), c.suit().id()));
	}
	return result;
}

} // namespace

struct GameView::GodotPlayer: PlayerId
{
	GameView& m_game;

	GodotPlayer(PlayerId id, GameView& game): m_game(game) { m_game.m_id = id; }

	void on_game_started();

	void on_auctions_started(array<int, 2>, CardSet, PlayerId);

	void on_bid_started(Contract, PlayerId);

	Bid do_bid(Contract);

	void on_bid_done(Bid, Contract);

	void on_auctions_done(Contract);

	void on_trick_started(array<int, 2>, PlayerId);

	void on_turn_started(CardSet, array<int, 4>, CardList, PlayerId);

	void on_your_turn_started(CardSet my_hand, std::array<int, 4> hands_size, CardList trick, CardSet playable);

	Card play_turn(CardSet, array<int, 4>, CardList, CardSet);

	void on_turn_played(CardSet, array<int, 4>, CardList);

	void on_trick_played(CardList, PlayerId, array<int, 2>);

	void on_round_played(array<CardList, 2>, array<int, 2>, Team, array<int, 2>);

	void on_game_played(array<int, 2>);
};

void GameView::_register_methods()
{
	register_method("_process", &GameView::_process);
	register_method("available_player_types", &GameView::available_player_types);
	register_method("start_local_game", &GameView::start_local_game);
	register_method("do_bid", &GameView::do_bid);
	register_method("do_play", &GameView::do_play);
	register_method("game_status", &GameView::game_status);
	register_method("game_score", &GameView::game_score);
	register_method("round_score", &GameView::round_score);
	register_method("round_starter", &GameView::round_starter);
	register_method("hand", &GameView::hand);
	register_method("nb_cards", &GameView::nb_cards);
	register_method("bid", &GameView::bid);
	register_method("trump", &GameView::trump);
	register_method("taker", &GameView::taker);
	register_method("current_player", &GameView::current_player);
	register_method("trick_starter", &GameView::trick_starter);
	register_method("trick", &GameView::trick);

	register_signal<GameView>("game_started");
	register_signal<GameView>("auctions_started",
			"starting_player",
			GODOT_VARIANT_TYPE_INT,
			"cards",
			GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GameView>("bid_started", "player", GODOT_VARIANT_TYPE_INT);
	register_signal<GameView>("bid_done",
			"player",
			GODOT_VARIANT_TYPE_INT,
			"value",
			GODOT_VARIANT_TYPE_INT,
			"suit",
			GODOT_VARIANT_TYPE_INT);
	register_signal<GameView>("auctions_done",
			"winning_player",
			GODOT_VARIANT_TYPE_INT,
			"value",
			GODOT_VARIANT_TYPE_INT,
			"suit",
			GODOT_VARIANT_TYPE_INT);
	register_signal<GameView>("trick_started",
			"cards",
			GODOT_VARIANT_TYPE_ARRAY,
			"starting_player",
			GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GameView>("turn_started", "player", GODOT_VARIANT_TYPE_INT);
	register_signal<GameView>("turn_played", "player", GODOT_VARIANT_TYPE_INT, "trick", GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GameView>("trick_played",
			"trick",
			GODOT_VARIANT_TYPE_ARRAY,
			"winning_player",
			GODOT_VARIANT_TYPE_ARRAY,
			"round_score",
			GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GameView>("round_played",
			"tricks",
			GODOT_VARIANT_TYPE_ARRAY,
			"round_score",
			GODOT_VARIANT_TYPE_ARRAY,
			"winning_team",
			GODOT_VARIANT_TYPE_INT,
			"game_score",
			GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GameView>("game_played ", "game_score", GODOT_VARIANT_TYPE_ARRAY);
}

void GameView::_init() {}

void GameView::_process(float)
{
	vector<function<void()>> signals;
	{
		lock_guard<mutex> lock(m_mutex);
		swap(signals, m_signals);
	}
	for (auto&& sig: signals)
		sig();
}

Array GameView::available_player_types() const
{
	Array result;
	for (auto&& p: g_player_factories) {
		result.append(p.first.c_str());
	}
	return result;
}

int GameView::bid() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_bid;
}

int GameView::current_player() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_current_player;
}

int GameView::game_score(int team) const
{
	lock_guard<mutex> lock(m_mutex);
	return m_game_score[team];
}

int GameView::game_status() const
{
	lock_guard<mutex> lock(m_mutex);
	return int(m_game_status);
}

Array GameView::hand() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_hand;
}

int GameView::nb_cards(int player) const
{
	lock_guard<mutex> lock(m_mutex);
	return m_nb_cards[player];
}

int GameView::round_score(int team) const
{
	lock_guard<mutex> lock(m_mutex);
	return m_round_score[team];
}

int GameView::round_starter() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_round_starter;
}

Array GameView::round_tricks() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_round_tricks;
}

int GameView::round_winners() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_round_winners;
}

void GameView::start_local_game(String east, String north, String west)
{
	if (!m_local_game_thread.joinable())
		return;
	m_local_game.player(SOUTH).init<GodotPlayer>(*this);
	g_player_factories.at(east.utf8().get_data())(m_local_game.player(EAST));
	g_player_factories.at(north.utf8().get_data())(m_local_game.player(NORTH));
	g_player_factories.at(west.utf8().get_data())(m_local_game.player(WEST));
	m_local_game_thread = thread([&]() { m_local_game.play_game(); });
}

int GameView::taker() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_taker;
}

Array GameView::trick() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_trick;
}

int GameView::trick_starter() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_trick_starter;
}

int GameView::trump() const
{
	lock_guard<mutex> lock(m_mutex);
	return m_trump;
}

void GameView::GodotPlayer::on_game_started()
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::game;
	m_game.m_game_score = {0, 0};

	m_game.m_signals.push_back([this]() { m_game.emit_signal("game_started"); });
}

void GameView::GodotPlayer::on_auctions_started(array<int, 2>, CardSet hand, PlayerId starter)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::auctions;
	m_game.m_round_starter = starter.id();
	m_game.m_round_score = {0, 0};
	m_game.m_hand = to_godot(hand);
	m_game.m_nb_cards = {8, 8, 8, 8};
	m_game.m_bid = 0;

	m_game.m_signals.push_back(
			[=]() { m_game.emit_signal("auctions_started", m_game.m_hand, m_game.m_round_starter); });
}

void GameView::GodotPlayer::on_bid_started(Contract, PlayerId player)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	if (player == m_game.m_id)
		return; // case handled by do_bid
	m_game.m_game_status = Status::bid;
	m_game.m_current_player = player.id();

	m_game.m_signals.push_back([=]() { m_game.emit_signal("bid_started", m_game.m_current_player); });
}

Bid GameView::GodotPlayer::do_bid(Contract)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::bid;
	m_game.m_current_player = m_game.m_id.id();

	m_game.m_signals.push_back([=]() { m_game.emit_signal("bid_started", m_game.m_current_player); });

	while (m_game.m_game_status == Status::bid && m_game.m_current_player == m_game.m_id.id()) {
		m_game.m_condition.wait(lock);
	}
	return m_game.m_requested_bid;
}

void GameView::do_bid(int value, int trump)
{
	lock_guard<mutex> lock(m_mutex);
	if (m_game_status != Status::bid || m_current_player != m_id.id())
		return;
	m_requested_bid = {uint8_t(value), Card::SUITS[trump]};
	m_game_status = Status::auctions;

	m_condition.notify_one();
}

void GameView::GodotPlayer::on_bid_done(Bid, Contract current)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::auctions;
	m_game.m_taker = current.taker.id();
	m_game.m_bid = Bid::VALUES[current.value];
	m_game.m_trump = current.trump.id();

	m_game.m_signals.push_back([=]() { m_game.emit_signal("bid_done", m_game.m_taker, m_game.m_bid, m_game.m_trump); });
}

void GameView::GodotPlayer::on_auctions_done(Contract)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::round;

	m_game.m_signals.push_back([=]() { m_game.emit_signal("auctions_done"); });
}

void GameView::GodotPlayer::on_trick_started(array<int, 2>, PlayerId starter)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::trick;
	m_game.m_trick_starter = starter.id();
	m_game.m_trick.clear();

	m_game.m_signals.push_back([=]() { m_game.emit_signal("trick_started", m_game.m_trick_starter); });
}

void GameView::GodotPlayer::on_turn_started(CardSet, array<int, 4>, CardList, PlayerId player)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	if (player == m_game.m_id)
		return; // case handled by play_turn
	m_game.m_game_status = Status::turn;
	m_game.m_current_player = player.id();

	m_game.m_signals.push_back([=]() { m_game.emit_signal("turn_started", m_game.m_current_player); });
}

void GameView::GodotPlayer::on_your_turn_started(
		CardSet my_hand, std::array<int, 4> hands_size, CardList trick, CardSet playable)
{
	// handled by play_turn
}

Card GameView::GodotPlayer::play_turn(CardSet, array<int, 4>, CardList, CardSet playable)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::turn;
	m_game.m_current_player = m_game.m_id.id();
	m_game.m_playable = to_godot(playable);

	m_game.m_signals.push_back([=]() { m_game.emit_signal("turn_started", m_game.m_current_player); });

	while (m_game.m_game_status == Status::turn && m_game.m_current_player == m_game.m_id.id())
		m_game.m_condition.wait(lock);
	return m_game.m_requested_play;
}


void GameView::do_play(int value, int suit)
{
	lock_guard<mutex> lock(m_mutex);
	if (m_game_status != Status::turn || m_current_player != m_id.id())
		return;
	m_requested_play = Card{Card::SUITS[suit], Card::VALUES[value]};
	m_game_status = Status::trick;

	m_condition.notify_one();
}

void GameView::GodotPlayer::on_turn_played(CardSet my_hand, array<int, 4> hands_size, CardList trick)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::trick;
	m_game.m_hand = to_godot(my_hand);
	m_game.m_nb_cards = hands_size;
	m_game.m_trick = to_godot(trick);

	m_game.m_signals.push_back([=]() {
		m_game.emit_signal("turn_played", m_game.m_hand, Array::make(hands_size[0], hands_size[1]), m_game.m_trick);
	});
}

void GameView::GodotPlayer::on_trick_played(CardList trick, PlayerId winner, array<int, 2> score)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::round;
	m_game.m_round_score = score;
	m_game.m_trick_starter = winner.id();
	m_game.m_trick = to_godot(trick);

	m_game.m_signals.push_back([=]() {
		m_game.emit_signal("trick_played", m_game.m_trick, m_game.m_trick_starter, Array::make(score[0], score[1]));
	});
}

void GameView::GodotPlayer::on_round_played(
		array<CardList, 2> tricks, array<int, 2>, Team winning_team, array<int, 2> game_score)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::game;
	m_game.m_game_score = game_score;
	m_game.m_round_tricks = Array::make(to_godot(tricks[0]), to_godot(tricks[1]));
	m_game.m_round_winners = winning_team.id();

	m_game.m_signals.push_back([=]() {
		m_game.emit_signal("round_played",
				m_game.m_round_tricks,
				m_game.m_round_winners,
				Array::make(game_score[0], game_score[1]));
	});
}

void GameView::GodotPlayer::on_game_played(array<int, 2>)
{
	unique_lock<mutex> lock(m_game.m_mutex);
	m_game.m_game_status = Status::stopped;

	m_game.m_signals.push_back([=]() { m_game.emit_signal("game_played"); });
}
