#include "game.cpp.hpp"
#include "dynamic_player.hpp"

DynamicPlayer::VirtualPlayer::~VirtualPlayer() = default;

template class Game<DynamicPlayer>;
