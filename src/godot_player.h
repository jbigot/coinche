#include <Godot.hpp>
#include <Sprite.hpp>

#include "player.h"

namespace godot {

class GodotPlayer:
		public Node,
		public Player
{
	GODOT_CLASS(GodotPlayer, Node)

public:
	static void _register_methods ();

	GodotPlayer();

	~GodotPlayer();

	void _init();

	void _process(float);

};

}
