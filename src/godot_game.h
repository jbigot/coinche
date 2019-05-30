#pragma once

#include <Godot.hpp>
#include <Reference.hpp>

#include "game.h"

namespace godot {

class LocalGame:
		public Reference
{
	GODOT_CLASS(LocalGame, Reference)

	Game<DynamicPlayer> m_game;

public:
	static void _register_methods ();

	void _init();

	void start();

};

}
