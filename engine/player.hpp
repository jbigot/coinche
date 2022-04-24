#pragma once

#include "game_info.hpp"
#ifdef DOC_ONLY
#include <game_round.hpp>
#endif

class GameRound;

class Player
{
public:
	Player(PlayerId id) {}

	/** Called when starting a game
	 */
	void on_game_started() {}

	/** Called when starting a round in a game
	 * \param score the current score of each Team
	 * \param my_hand the cards of the player
	 * \param starter the player that will play first
	 */
	void on_auctions_started(std::array<int, 2> score, CardSet my_hand, PlayerId starter) {}

	/** Called just before a player is allowed to make a bid
	 * \param auction the current highest auction
	 * \param player the player that will bid
	 */
	void on_bid_started(Contract auction, PlayerId player) {}

	/** Called just after a player makes a bid
	 * \param bid the bid just made by the player
	 * \param auction the current highest auction
	 */
	void on_bid_done(Bid bid, Contract auction) {}

	/** Called when the auction process is done
	 * \param auction the selected highest auction
	 */
	void on_auctions_done(Contract auction) {}

	/** Called at the beginning of a trick
	 * \param score the value of the cards taken by each team
	 * \param starter the player that will start the trick
	 */
	void on_trick_started(std::array<int, 2> score, PlayerId starter) {}

	/** Called just before a player plays its card
	 * \param my_hand the cards of the player
	 * \param hands_size the number of card in the hands of each player
	 * \param trick the cards on the table, starting with that of the trick starter
	 * \param player the player whose turn it is
	 */
	void on_turn_started(CardSet my_hand, std::array<int, 4> hands_size, CardList trick, PlayerId player) {}

	/** Called just before this player plays its card
	 * \param my_hand the cards of the player
	 * \param hands_size the number of card in the hands of each player
	 * \param trick the cards on the table, starting with that of the trick starter
	 * \param playable the cards that can actually be played according to the rules
	 */
	void on_your_turn_started(CardSet my_hand, std::array<int, 4> hands_size, CardList trick, CardSet playable) {}

	/** Called just after a player has played its card
	 * \param my_hand the cards of the player
	 * \param hands_size the number of card in the hands of each player
	 * \param trick the cards on the table, starting with that of the trick starter
	 */
	void on_turn_played(CardSet my_hand, std::array<int, 4> hands_size, CardList trick) {}

	/** Called just after a trick has been played
	 * \param trick the cards that were just collected by the winning team
	 * \param winner the player that won the trick
	 * \param score the updated value of the cards taken by each team, including this last trick
	 */
	void on_trick_played(CardList trick, PlayerId winner, std::array<int, 2> score) {}

	/** Called at the end of a round, once everybody played their cards
	 * \param tricks the cards collected by each team
	 * \param round_score the value of the cards taken by each team in this round
	 * \param winner the team that won the round
	 * \param game_score the current score of each Team
	 */
	void on_round_played(std::array<CardList, 2> tricks, std::array<int, 2> round_score, Team winner,
			std::array<int, 2> game_score)
	{}

	/** Called at the end of a round, once everybody played their cards
	 * \param score the final score of each Team
	 */
	void on_game_played(std::array<int, 2> score) {}
};

class ClosedPlayerBase
{
public:
	ClosedPlayerBase(PlayerId id) {}

#ifdef DOC_ONLY
	/** Make a bid
	 * \param auction the current highest auction
	 * \return the bid to make
	 */
	Bid do_bid(Auction auction);

	/** Play ones turn
	 * \param my_hand the cards of the player
	 * \param hands_size the number of card in the hands of each player
	 * \param trick the cards on the table, starting with that of the trick starter
	 * \param playable the cards that can actually be played according to the rules
	 * \return the card to play
	 */
	Card play_turn(CardSet my_hand, std::array<int, 4> hands_size, CardList trick, CardSet playable);
#endif // DOC_ONLY
};

class OpenPlayerBase
{
public:
	OpenPlayerBase(PlayerId id) {}

#ifdef DOC_ONLY
	/** Make a bid
	 * \param auction the current highest auction
	 * \return the bid to make
	 */
	Bid do_bid(GameRound const& state);

	/** Play ones turn
	 * \param state
	 * \param hands_size the number of card in the hands of each player
	 * \param playable the cards that can actually be played according to the rules
	 * \return the card to play
	 */
	Card play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable);
#endif // DOC_ONLY
};

template <class C>
concept OpenPlayer = std::is_base_of_v<OpenPlayerBase, C>;
