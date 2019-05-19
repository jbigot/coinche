#include "godot_player.h"

using namespace godot;

void GodotPlayer::_register_methods()
{
    register_method("_process", &GodotPlayer::_process);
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

