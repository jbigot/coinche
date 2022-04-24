#include <iostream>

#include "game.cpp.hpp"
#include "game.hpp"
#include "hands_storing.hpp"
#include "random_player.hpp"
#include "traits_player.hpp"

using namespace std;

int main()
{
	Game<HandsStoring> g;
	g.play_game();
	cerr << "Goodbye!" << endl;
}
