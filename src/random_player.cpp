#include "game.h"
#include "random_player.h"

using namespace std;

RandomPlayer::RandomPlayer ( Hand& hand ):
		Player(hand),
		m_rand(random_device()())
{
}

void RandomPlayer::on_turn_started()
{
	hand().play(hand().playable()[uniform_int_distribution<int>(0, hand().playable().size())(m_rand)]);
}

