#include "game.h"

#include "player.h"

using namespace std;

Player::Player ( Hand& hand ):
		m_hand(hand)
{
	m_hand.register_player(this);
}

Player::~Player() = default;

Game& Player::game()
{
	return m_hand.game();
}
