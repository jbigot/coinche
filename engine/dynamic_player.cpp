#include "dynamic_player.hpp"
#include "game.cpp.hpp"

DynamicPlayer::VirtualPlayer::~VirtualPlayer() = default;

template class Game<DynamicPlayer>;
