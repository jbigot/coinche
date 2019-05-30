#include "godot_game.h"

using namespace godot;

void LocalGame::_register_methods()
{
	register_method("start", &LocalGame::start);
}

void LocalGame::_init()
{
	m_game.player(SOUTH).init<RandomPlayer>();
	m_game.player(EAST).init<RandomPlayer>();
	m_game.player(NORTH).init<RandomPlayer>();
	m_game.player(WEST).init<RandomPlayer>();
}

void LocalGame::start()
{
	m_game.playGame();
}
