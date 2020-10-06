#include <iomanip>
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
	std::array<unsigned long, 32> total_playable_by_turn = {0};
	for (long nb_rounds = 1; combinatory >= 0;) {
		g.play_game(-1, 1);
		std::array<unsigned long, 32> nb_playable_by_turn = {0};
		long round_combinatory = 1;
		for (auto pid: PlayerId::ALL) {
			for (auto tid: view::iota(0, 32)) {
				nb_playable_by_turn[tid] += g.player(pid).nb_playable_by_turn[tid];
				total_playable_by_turn[tid] += g.player(pid).nb_playable_by_turn[tid];
			}
			g.player(pid).reset();
		}
		if (nb_playable_by_turn[0] == 0) {
			continue;
		}
		for (auto nb_playable: nb_playable_by_turn) {
			round_combinatory *= nb_playable;
		}
		combinatory += round_combinatory;
		if (!(nb_rounds % 10000)) {
			double local_comb = 1.;
			for (auto nb_playable: total_playable_by_turn) {
				local_comb *= nb_playable * 1. / nb_rounds;
			}
			cout.precision(4);
			cout << "Mean combinatory: " << left << setw(10) << (1. * combinatory / nb_rounds) << " or " << left
				 << setw(10) << local_comb << endl;
		}
		++nb_rounds;
	}
}
