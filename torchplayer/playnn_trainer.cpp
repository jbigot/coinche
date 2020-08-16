#include <iostream>

#include "dynamic_player.hpp"
#include "game.hpp"
#include "torchopentrainer.hpp"

using namespace std;

int main()
{
	Game g;
	g.player(SOUTH).init<TorchOpenTrainer>();
	g.player(EAST).init<TorchOpenTrainer>();
	g.player(NORTH).init<TorchOpenTrainer>();
	g.player(WEST).init<TorchOpenTrainer>();
	g.playGame();
	cerr << "Goodbye!" << endl;
}
