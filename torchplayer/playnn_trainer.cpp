#include <iostream>

#include "dynamic_player.hpp"
#include "game.hpp"
#include "torchopentrainer.hpp"

using namespace std;

int main()
{
	auto shared_info = TorchOpenTrainer::make_shared_info();
	Game g;
	g.player(SOUTH).init<TorchOpenTrainer>(shared_info);
	g.player(EAST).init<TorchOpenTrainer>(shared_info);
	g.player(NORTH).init<TorchOpenTrainer>(shared_info);
	g.player(WEST).init<TorchOpenTrainer>(shared_info);
	g.playGame();
	cerr << "Goodbye!" << endl;
}
