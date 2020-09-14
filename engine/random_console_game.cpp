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
	std::array<CardSet, 4> shared_hands;
// 	g.player(SOUTH).init<TraitsPlayer<ConsolePlayer, HandSharing, Printing>>(make_tuple(), make_tuple(reference_wrapper(shared_hands)), make_tuple());
	g.player(SOUTH).init<TraitsPlayer<RandomPlayer, HandSharing, Printing>>(make_tuple(), make_tuple(reference_wrapper(shared_hands)));
	g.player(EAST).init<MonteCarloPlayer>(shared_hands);
	g.player(NORTH).init<TraitsPlayer<RandomPlayer, HandSharing>>(make_tuple(), make_tuple(reference_wrapper(shared_hands)));
	g.player(WEST).init<MonteCarloPlayer>(shared_hands);
	g.playGame();
	cerr << "Goodbye!" << endl;
}
