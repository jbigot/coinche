#pragma once

#include <functional>
#include <string>
#include <unordered_map>

#include <Godot.hpp>
#include <Node.hpp>

#include "game.h"

using namespace godot;
using namespace std;

class GameView;

class LocalGame:
	public Node
{
	GODOT_CLASS( LocalGame, Reference )

	Game<DynamicPlayer> m_game;

	static const unordered_map<string, function<void( DynamicPlayer& )>> s_player_factories;

public:
	LocalGame();
	
	static void _register_methods();

	// godot accessible functions

	void _init();

	void start();

	Array get_player_types();

	void set_player_type( int, String );

	void connect( GameView*, int );

};
