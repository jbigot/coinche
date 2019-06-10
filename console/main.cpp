#include <iostream>

#include "console_player.hpp"
#include "dynamic_player.hpp"
#include "game.hpp"
#include "printing_random_player.hpp"
#include "random_player.hpp"

using namespace std;

int main()
{
	Game g;
	g.player(SOUTH).init<PrintingRandomPlayer>();
	g.player(SOUTH).init<ConsolePlayer>();
	g.player(EAST).init<RandomPlayer>();
	g.player(NORTH).init<RandomPlayer>();
	g.player(WEST).init<RandomPlayer>();
	g.playGame();
	cerr << "Goodbye!" << endl;
}
