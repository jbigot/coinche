#include <iostream>
#include <tuple>

#include "console_player.hpp"
#include "dynamic_player.hpp"
#include "game.hpp"
#include "monte_carlo_player.hpp"
#include "printing.hpp"
#include "random_player.hpp"
#include "traits_player.hpp"

using namespace std;

int main()
{
	Game g;
	// 	g.player(SOUTH).init<TraitsPlayer<ConsolePlayer, Printing>>();
	g.player(SOUTH).init<TraitsPlayer<RandomPlayer, Printing>>(make_tuple(), make_tuple());
	g.player(EAST).init<MonteCarloPlayer>();
	g.player(NORTH).init<RandomPlayer>();
	g.player(WEST).init<MonteCarloPlayer>();
	g.play_game();
	cerr << "Goodbye!" << endl;
}
