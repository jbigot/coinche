#include <iostream>

#include "console_player.h"
#include "random_player.h"
#include "game.h"
#include "range.h"

using namespace std;

int main()
{
	Game g;
	ConsolePlayer south(g.hands()[0]);
	RandomPlayer east(g.hands()[1]);
	RandomPlayer north(g.hands()[2]);
	RandomPlayer west(g.hands()[3]);
	g.start();
}
