#include <iostream>

#include "console_player.h"
#include "game.h"
#include "main_loop.h"
#include "printing_random_player.h"
#include "random_player.h"

using namespace std;

int main()
{
	MainLoop l;
	Game g(l);
// 	PrintingRandomPlayer south(g.hands()[0]);
	ConsolePlayer south(g.hands()[0]);
	RandomPlayer east(g.hands()[1]);
	RandomPlayer north(g.hands()[2]);
// 	ConsolePlayer north(g.hands()[2]);
	RandomPlayer west(g.hands()[3]);
	l.start();
	cerr << "Goodbye!"<<endl;
}
