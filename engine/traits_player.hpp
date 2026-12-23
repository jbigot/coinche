/** \file
 * Composing players.
 */
#pragma once

#include <tuple>

#include "game_info.hpp"
#include "player.hpp"

/** A player made of several: TraitsPlayer<RandomPlayer, HandsStoring> plays like a RandomPlayer
 * and also records hands
 *
 * Every hook is forwarded to each trait, in order. do_bid() and play_turn() come from the one
 * trait that defines them. Constructor arguments are given per trait, as tuples.
 */
template <class... Traits>
class TraitsPlayer;

template <>
class TraitsPlayer<>: public Player
{
public:
	TraitsPlayer(PlayerId id): Player(id) {}
};

template <class FirstTrait, class... Traits>
class TraitsPlayer<FirstTrait, Traits...>
		: public FirstTrait
		, public TraitsPlayer<Traits...>
{
public:
	TraitsPlayer(PlayerId id): FirstTrait(id), TraitsPlayer<Traits...>(id) {}

	template <class FirstArg, class... Args>
	TraitsPlayer(PlayerId id, FirstArg arg, Args... args)
			: FirstTrait(std::make_from_tuple<FirstTrait>(std::tuple_cat(std::make_tuple(id), arg)))
			, TraitsPlayer<Traits...>(id, args...)
	{}

	void on_game_started()
	{
		FirstTrait::on_game_started();
		TraitsPlayer<Traits...>::on_game_started();
	}

	void on_auctions_started(std::array<int, 2> score, CardSet hand, PlayerId starter)
	{
		FirstTrait::on_auctions_started(score, hand, starter);
		TraitsPlayer<Traits...>::on_auctions_started(score, hand, starter);
	}

	void on_bid_started(Contract auction, PlayerId player)
	{
		FirstTrait::on_bid_started(auction, player);
		TraitsPlayer<Traits...>::on_bid_started(auction, player);
	}

	void on_bid_done(Bid bid, Contract auction)
	{
		FirstTrait::on_bid_done(bid, auction);
		TraitsPlayer<Traits...>::on_bid_done(bid, auction);
	}

	void on_auctions_done(Contract auction)
	{
		FirstTrait::on_auctions_done(auction);
		TraitsPlayer<Traits...>::on_auctions_done(auction);
	}

	void on_trick_started(std::array<int, 2> score, PlayerId starter)
	{
		FirstTrait::on_trick_started(score, starter);
		TraitsPlayer<Traits...>::on_trick_started(score, starter);
	}

	void on_turn_started(CardSet my_hand, std::array<int, 4> hands_size, CardList trick,
			PlayerId player)
	{
		FirstTrait::on_turn_started(my_hand, hands_size, trick, player);
		TraitsPlayer<Traits...>::on_turn_started(my_hand, hands_size, trick, player);
	}

	void on_your_turn_started(GameRound const& state, std::array<int, 4> hands_size,
			CardSet playable)
	{
		FirstTrait::on_your_turn_started(state, hands_size, playable);
		TraitsPlayer<Traits...>::on_your_turn_started(state, hands_size, playable);
	}

	void on_turn_played(CardSet my_hand, std::array<int, 4> hands_size, CardList trick)
	{
		FirstTrait::on_turn_played(my_hand, hands_size, trick);
		TraitsPlayer<Traits...>::on_turn_played(my_hand, hands_size, trick);
	}

	void on_trick_played(CardList trick, PlayerId winner, std::array<int, 2> score)
	{
		FirstTrait::on_trick_played(trick, winner, score);
		TraitsPlayer<Traits...>::on_trick_played(trick, winner, score);
	}

	void on_round_played(std::array<CardList, 2> tricks, std::array<int, 2> round_score,
			Team winner, std::array<int, 2> game_score)

	{
		FirstTrait::on_round_played(tricks, round_score, winner, game_score);
		TraitsPlayer<Traits...>::on_round_played(tricks, round_score, winner, game_score);
	}

	void on_game_played(std::array<int, 2> score)
	{
		FirstTrait::on_game_played(score);
		TraitsPlayer<Traits...>::on_game_played(score);
	}
};
