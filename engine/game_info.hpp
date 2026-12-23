/** \file
 * Who plays and what is bid: teams, players, bids and contracts.
 */
#pragma once

#include <array>

#include "card.hpp"

/// One of the two teams, NS (SOUTH and NORTH) or EW (EAST and WEST); arithmetic wraps
class Team
{
	uint8_t m_id;

	static constexpr std::array<const char*, 4> NAMES = {"N/S", "E/W"};

	constexpr explicit Team(uint8_t id): m_id(id) {}

	friend class PlayerId;

public:
	static const Team NS;

	static const Team EW;

	static const std::array<Team, 2> ALL;

	constexpr Team(): m_id(2) {}

	constexpr uint8_t id() const { return m_id; }

	constexpr explicit operator bool() const { return !(m_id & 2); }

	constexpr const char* to_string() const
	{
		if (m_id < NAMES.size())
			return NAMES[m_id];
		return "<INVALID>";
	}

	constexpr bool operator!=(Team t) const { return m_id != t.m_id; }

	constexpr bool operator==(Team t) const { return m_id == t.m_id; }

	Team& operator++()
	{
		m_id = (m_id + 1) % 2;
		return *this;
	}

	Team& operator--()
	{
		m_id = (m_id + 3) % 2;
		return *this;
	}

	Team& operator+=(int v)
	{
		m_id = (m_id + v) % 2;
		return *this;
	}

	Team& operator-=(int v)
	{
		m_id = (((m_id - v) % 2) + 2) % 2;
		return *this;
	}
};

inline constexpr Team const Team::NS{0};

inline constexpr Team const Team::EW{1};

inline constexpr std::array<Team, 2> const Team::ALL{NS, EW};

static inline Team operator++(Team& p, int)
{
	Team result = p;
	++p;
	return result;
}

static inline Team operator--(Team& p, int)
{
	Team result = p;
	--p;
	return result;
}

static inline Team operator+(const Team& t, int v)
{
	Team result = t;
	result += v;
	return result;
}

static inline Team operator-(const Team& t, int v)
{
	Team result = t;
	result -= v;
	return result;
}

static inline std::ostream& operator<<(std::ostream& out, Team p)
{
	return out << p.to_string();
}

/** One of the four seats, in playing order SOUTH, EAST, NORTH, WEST; arithmetic wraps
 *
 * team() is id() % 2, so partners face each other.
 */
class PlayerId
{
	uint8_t m_id;

	static constexpr std::array<const char*, 4> NAMES = {"SOUTH", " EAST", "NORTH", " WEST"};

	constexpr explicit PlayerId(uint8_t id): m_id(id) {}

public:
	static const PlayerId SOUTH;

	static const PlayerId EAST;

	static const PlayerId NORTH;

	static const PlayerId WEST;

	static const std::array<PlayerId, 4> ALL;

	constexpr PlayerId(): m_id(4) {}

	constexpr uint8_t id() const { return m_id; }

	constexpr explicit operator bool() const { return !(m_id & 4); }

	constexpr const char* to_string() const
	{
		if (m_id < NAMES.size())
			return NAMES[m_id];
		return "<INVALID>";
	}

	constexpr bool operator!=(PlayerId v) const { return m_id != v.m_id; }

	constexpr bool operator==(PlayerId v) const { return m_id == v.m_id; }

	PlayerId& operator++()
	{
		m_id = (m_id + 1) % 4;
		return *this;
	}

	PlayerId& operator--()
	{
		m_id = (m_id + 3) % 4;
		return *this;
	}

	PlayerId& operator+=(int v)
	{
		m_id = (((m_id + v) % 4) + 4) % 4;
		return *this;
	}

	PlayerId& operator-=(int v)
	{
		m_id = (((m_id - v) % 4) + 4) % 4;
		return *this;
	}

	constexpr Team team() const { return Team{static_cast<uint8_t>(m_id % 2)}; }
};

inline constexpr PlayerId const PlayerId::SOUTH{0};

inline constexpr PlayerId const PlayerId::EAST{1};

inline constexpr PlayerId const PlayerId::NORTH{2};

inline constexpr PlayerId const PlayerId::WEST{3};

inline constexpr std::array<PlayerId, 4> const PlayerId::ALL{SOUTH, EAST, NORTH, WEST};

static constexpr PlayerId SOUTH = PlayerId::SOUTH;

static constexpr PlayerId EAST = PlayerId::EAST;

static constexpr PlayerId NORTH = PlayerId::NORTH;

static constexpr PlayerId WEST = PlayerId::WEST;

static inline PlayerId operator++(PlayerId& p, int)
{
	PlayerId result = p;
	++p;
	return result;
}

static inline PlayerId operator--(PlayerId& p, int)
{
	PlayerId result = p;
	--p;
	return result;
}

static inline PlayerId operator+(const PlayerId& p1, int v)
{
	PlayerId result = p1;
	result += v;
	return result;
}

static inline PlayerId operator-(const PlayerId& p1, int v)
{
	PlayerId result = p1;
	result -= v;
	return result;
}

static inline std::ostream& operator<<(std::ostream& out, PlayerId p)
{
	return out << p.to_string();
}

/// A bid: value is an index in VALUES (0 passes, 12 is 250, 13 is 270), trump the suit asked
struct Bid
{
	static constexpr std::array<int, 14> VALUES = {0, 82, 90, 100, 110, 120, 130, 140, 150, 160, 170, 180, 250, 270};

	uint8_t value;

	Suit trump;
};

/// The highest bid so far, or at the end of the auction, with the player who made it
struct Contract: Bid
{
	PlayerId taker;
};

/// A trick with its winner (unused so far)
struct TrickInfo
{
	CardList cards;

	PlayerId winner;
};
