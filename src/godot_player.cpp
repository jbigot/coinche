#include "godot_player.h"

using namespace godot;

void GodotPlayer::_register_methods()
{
	register_method("_process", &GodotPlayer::_process);
	register_signal<GodotPlayer>("game_started");
	register_signal<GodotPlayer>("auctions_started", "starting_player", GODOT_VARIANT_TYPE_INT,  "cards", GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GodotPlayer>("bid_done", "player", GODOT_VARIANT_TYPE_INT, "value", GODOT_VARIANT_TYPE_INT, "suit", GODOT_VARIANT_TYPE_INT);
	register_signal<GodotPlayer>("auctions_done", "winning_player", GODOT_VARIANT_TYPE_INT, "value", GODOT_VARIANT_TYPE_INT, "suit", GODOT_VARIANT_TYPE_INT);
	register_signal<GodotPlayer>("trick_started", "cards", GODOT_VARIANT_TYPE_ARRAY,  "starting_player", GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GodotPlayer>("turn_played", "player", GODOT_VARIANT_TYPE_INT,  "trick", GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GodotPlayer>("trick_played", "trick", GODOT_VARIANT_TYPE_ARRAY, "winning_player", GODOT_VARIANT_TYPE_ARRAY, "round_score", GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GodotPlayer>("round_played", "tricks", GODOT_VARIANT_TYPE_ARRAY, "round_score", GODOT_VARIANT_TYPE_ARRAY, "winning_team", GODOT_VARIANT_TYPE_INT, "game_score", GODOT_VARIANT_TYPE_ARRAY);
	register_signal<GodotPlayer>("game_played ", "game_score", GODOT_VARIANT_TYPE_ARRAY);
}

GodotPlayer::GodotPlayer()
{
}

GodotPlayer::~GodotPlayer()
{
}

void GodotPlayer::_init()
{
}

void GodotPlayer::_process(float)
{
}

