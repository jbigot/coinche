#pragma once

#include <memory>

#include "game_info.hpp"
#include "game_round.hpp"
#include "player.hpp"

/** A seat whose player type is chosen at run time, for Game<> when seats differ
 *
 * Call init<P>(args...) before the game starts; every hook is then forwarded to that P through
 * a virtual call.
 */
class DynamicPlayer: public Player
{
private:
	struct VirtualPlayer: Player
	{
		VirtualPlayer(PlayerId id): Player(id) {}

		virtual ~VirtualPlayer();

		virtual void on_game_started() {}

		virtual void on_auctions_started(std::array<int, 2>, CardSet, PlayerId) {}

		virtual void on_bid_started(Contract, PlayerId) {}

		virtual Bid do_bid(Contract) = 0;

		virtual void on_bid_done(Bid, Contract) {}

		virtual void on_auctions_done(Contract) {}

		virtual void on_trick_started(std::array<int, 2>, PlayerId) {}

		virtual void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId) {}

		virtual void on_your_turn_started(GameRound const&, std::array<int, 4>, CardSet) {}

		virtual Card play_turn(GameRound const&, std::array<int, 4>, CardSet) = 0;

		virtual void on_turn_played(CardSet, std::array<int, 4>, CardList) {}

		virtual void on_trick_played(CardList, PlayerId, std::array<int, 2>) {}

		virtual void on_round_played(std::array<CardList, 2>, std::array<int, 2>, Team,
				std::array<int, 2>)
		{}

		virtual void on_game_played(std::array<int, 2>) {}
	};

	template <class P>
	struct PlayerWrapper: VirtualPlayer
	{
		P m_p;

		template <typename... Args>
		PlayerWrapper(PlayerId id, Args&&... args)
				: VirtualPlayer(id)
				, m_p(id, std::forward<Args>(args)...)
		{}

		PlayerWrapper(PlayerId, P&& args): m_p(args) {}

		void on_game_started() override { m_p.on_game_started(); }

		void on_auctions_started(std::array<int, 2> score, CardSet hand, PlayerId starter) override
		{
			m_p.on_auctions_started(score, hand, starter);
		}

		void on_bid_started(Contract auction, PlayerId player) override
		{
			m_p.on_bid_started(auction, player);
		}

		Bid do_bid(Contract auction) override { return m_p.do_bid(auction); }

		void on_bid_done(Bid bid, Contract auction) override { m_p.on_bid_done(bid, auction); }

		void on_auctions_done(Contract auction) override { m_p.on_auctions_done(auction); }

		void on_trick_started(std::array<int, 2> score, PlayerId player) override
		{
			m_p.on_trick_started(score, player);
		}

		void on_turn_started(CardSet my_hand, std::array<int, 4> hands_size, CardList trick,
				PlayerId player) override
		{
			m_p.on_turn_started(my_hand, hands_size, trick, player);
		}

		void on_your_turn_started(GameRound const& state, std::array<int, 4> hands_size,
				CardSet playable) override
		{
			m_p.on_your_turn_started(state, hands_size, playable);
		}

		Card play_turn(GameRound const& state, std::array<int, 4> hands_size,
				CardSet playable) override
		{
			return m_p.play_turn(state, hands_size, playable);
		}

		void on_turn_played(CardSet my_hand, std::array<int, 4> hands_size, CardList trick) override
		{
			m_p.on_turn_played(my_hand, hands_size, trick);
		}

		void on_trick_played(CardList trick, PlayerId winner, std::array<int, 2> score) override
		{
			m_p.on_trick_played(trick, winner, score);
		}

		void on_round_played(std::array<CardList, 2> tricks, std::array<int, 2> round_score,
				Team winner, std::array<int, 2> game_score) override
		{
			m_p.on_round_played(tricks, round_score, winner, game_score);
		}

		void on_game_played(std::array<int, 2> score) override { m_p.on_game_played(score); }
	};

	std::unique_ptr<VirtualPlayer> m_p = nullptr;

	PlayerId m_id;

public:
	DynamicPlayer(PlayerId id): Player(id), m_id(id) {}

	/// Makes this seat a P built from (seat, args...), and returns it
	template <typename P, typename... Args>
	P& init(Args&&... args)
	{
		m_p = std::make_unique<PlayerWrapper<P>>(m_id, std::forward<Args>(args)...);
		return static_cast<PlayerWrapper<P>&>(*m_p.get()).m_p;
	}

	void on_game_started() { m_p->on_game_started(); }

	void on_auctions_started(std::array<int, 2> game_score, CardSet hand, PlayerId starter)
	{
		m_p->on_auctions_started(game_score, hand, starter);
	}

	void on_bid_started(Contract current, PlayerId player) { m_p->on_bid_started(current, player); }

	Bid do_bid(Contract current) { return m_p->do_bid(current); }

	void on_bid_done(Bid bid, Contract auction) { m_p->on_bid_done(bid, auction); }

	void on_auctions_done(Contract auction) { m_p->on_auctions_done(auction); }

	void on_trick_started(std::array<int, 2> round_score, PlayerId player)
	{
		m_p->on_trick_started(round_score, player);
	}

	void on_turn_started(CardSet my_hand, std::array<int, 4> hands_size, CardList trick,
			PlayerId player)
	{
		m_p->on_turn_started(my_hand, hands_size, trick, player);
	}
	void on_your_turn_started(GameRound const& state, std::array<int, 4> hands_size,
			CardSet playable)
	{
		m_p->on_your_turn_started(state, hands_size, playable);
	}

	Card play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable)
	{
		return m_p->play_turn(state, hands_size, playable);
	}

	void on_turn_played(CardSet my_hand, std::array<int, 4> hands_size, CardList trick)
	{
		m_p->on_turn_played(my_hand, hands_size, trick);
	}

	void on_trick_played(CardList trick, PlayerId winner, std::array<int, 2> score)
	{
		m_p->on_trick_played(trick, winner, score);
	}

	void on_round_played(std::array<CardList, 2> tricks, std::array<int, 2> round_score,
			Team winner, std::array<int, 2> game_score)
	{
		m_p->on_round_played(tricks, round_score, winner, game_score);
	}

	void on_game_played(std::array<int, 2> score) { m_p->on_game_played(score); }
};
