#include <iostream>

#include "game.cpp.hpp"
#include "game.hpp"
#include "hand_counting.hpp"
#include "random_player.hpp"
#include "traits_player.hpp"

using namespace std;

int main()
{
	Game<TraitsPlayer<RandomPlayer, HandCounting>> g;
	long combinatory = 0;
	for (long nb_rounds = 1; combinatory >= 0; ++nb_rounds) {
		g.playGame(-1, 1);
		long round_combinatory = 1.;
		for (auto pid: PlayerId::ALL) {
			for (auto nb_playable: g.player(pid).nb_playable_by_turn) {
				round_combinatory *= nb_playable;
			}
			g.player(pid).reset();
		}
		combinatory += round_combinatory;
		if (!(nb_rounds % 10000)) {
			cout << "Mean combinatory: " << (1. * combinatory / nb_rounds) << " (" << combinatory << "/" << nb_rounds
				 << ")" << endl;
		}
	}
}
