#pragma once

#include <array>

enum class Suit { SPADES, HEARTS, CLUBS, DIAMONDS };

constexpr std::array<Suit, 4> SUITS { Suit::SPADES, Suit::HEARTS, Suit::CLUBS, Suit::DIAMONDS };
