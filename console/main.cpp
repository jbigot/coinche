#include <iostream>

#include "console_player.h"
#include "dynamic_player.h"
#include "game.h"
#include "printing_random_player.h"
#include "random_player.h"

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
