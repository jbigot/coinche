#pragma once

#include <array>
#include <random>

#include "dynamic_player.hpp"
#include "game_info.hpp"
#include "game_round.hpp"

template <typename P = DynamicPlayer>
class Game: GameRound
{
	std::mt19937 m_rand;

	std::array<P, 4> m_players = {SOUTH, EAST, NORTH, WEST};

public:
	Game(): m_rand(std::mt19937(std::random_device()())) {}

	P& player(PlayerId id) { return m_players[id.id()]; }

	const P& player(PlayerId id) const { return m_players[id.id()]; }

	void setup_game(int max_score, int max_rounds);
	
    void setup_round();
	
    void deal();
    
	std::array<int, 2> play_game(int max_score = 1500, int max_rounds = -1);

	/** Run a round of auctions to select the contract
	 * \param starter the player starting the first hand of the round
	 * \param hands the hands of each of the 4 players
	 * \param game_score the score of each of the 2 teams
	 * \returns the selected contract
	 */
	Contract run_auctions(PlayerId starter, std::array<CardSet, 4> hands, std::array<int, 2> score);

	/** Let one player make a bid
	 * \param starter the player whose turn it is to bid
	 * \returns the proposed contract
	 */
	Bid run_bid(PlayerId);

	/** Plays a full round (all cards)
	 * \param auction the auction selected during the bidding phase
	 * \param starter the player starting the first hand of the round
	 * \param hands the hands of each of the 4 players
	 * \param game_score the score of each of the 2 teams
	 * \returns the cards collected by each of the 2 teams
	 */
	std::array<CardList, 2> play_round(
			Contract auction, PlayerId starter, std::array<CardSet, 4> hands, std::array<int, 2>& game_score);

	/** Plays a trick (one card for each player)
	 * \param auction the auction selected during the bidding phase
	 * \param hands the hands of each of the 4 players
	 * \param starter the player whose turn it is to play
	 * \param round_score the score of each of the 2 teams up to now in the round
	 * \returns the played cards and trick winner
	 */
	inline TrickInfo play_trick(
			Contract auction, std::array<CardSet, 4>& hands, PlayerId starter, std::array<int, 2>& round_score);

	/** Plays a trick (one card for one player)
	 * \param trump the current trump suit
	 * \param hands the hands of each of the 4 players
	 * \param trick the cards already played in the trick
	 * \param player the player whose turn it is to play
	 * \returns the played card
	 */
	Card play_turn(const Suit trump, std::array< CardSet, 4 >& hands, CardList& trick, const PlayerId player);
};

extern template class Game<DynamicPlayer>;
