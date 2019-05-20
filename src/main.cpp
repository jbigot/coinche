#include <iostream>

#include "console_player.h"
#include "game.h"
#include "polymorphic_player.h"
#include "polymorphic_forwarder_player.h"
#include "printing_random_player.h"
#include "random_player.h"

using namespace std;

int main()
{
	Game g;
	PolymorphicPlayer<PrintingRandomPlayer> south(g.players[SOUTH]);
// 	PolymorphicPlayer<ConsolePlayer> south(g.players[SOUTH]);
	PolymorphicPlayer<RandomPlayer> east(g.players[EAST]);
	PolymorphicPlayer<RandomPlayer> north(g.players[NORTH]);
	PolymorphicPlayer<RandomPlayer> west(g.players[WEST]);
	g.playGame();
	cerr << "Goodbye!"<<endl;
}
