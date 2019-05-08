#pragma once

#include <array>

enum class Player { SOUTH, EAST, NORTH, WEST };

constexpr std::array<Player, 4> PLAYERS { Player::SOUTH, Player::EAST, Player::NORTH, Player::WEST };
