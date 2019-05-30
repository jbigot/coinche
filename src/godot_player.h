#pragma once

#include <Godot.hpp>
#include <Node.hpp>

#include "player.h"

namespace godot {

class GodotPlayer:
		public Node
{
	GODOT_CLASS(GodotPlayer, Node)

public:
	static void _register_methods ();

	GodotPlayer();

	~GodotPlayer();

	void _init();

	void _process(float);

	void bid ( int, int );

	void play( int, int );

};

}
