#pragma once

#include <memory>

#include "game_info.h"

using namespace std;

class DynamicPlayer
{
private:
	struct VirtualPlayer
	{
		virtual ~VirtualPlayer();
		
		virtual void on_game_started () {}

		virtual void on_auctions_started ( PlayerId, CardSet ) {}
	
		virtual void on_bid_started ( PlayerId ) {}

		virtual Bid do_bid ( Auction ) = 0;

		virtual void on_bid_done ( PlayerId, Bid, Auction ) {}

		virtual void on_auctions_done ( Auction ) {}

		virtual void on_trick_started ( CardSet, PlayerId ) {}
	
		virtual void on_turn_started ( PlayerId ) {}
		
		virtual Card play_turn ( CardList, CardSet, CardSet ) = 0;

		virtual void on_turn_played ( PlayerId, CardList ) {}

		virtual void on_trick_played ( CardList, PlayerId, array<int, 2> ) {}

		virtual void on_round_played ( array<CardList, 2>, array<int, 2>, int, array<int, 2> ) {}

		virtual void on_game_played ( array<int, 2> ) {}

	};

	template<class P>
	struct PlayerWrapper:
			VirtualPlayer
	{
		P m_p;
		
		template<typename... Args>
		PlayerWrapper ( PlayerId id, Args&&... args ): m_p(id, forward<Args>(args)...) {}
		
		void on_game_started () override { m_p.on_game_started(); }

		void on_auctions_started ( PlayerId starter, CardSet hand ) override { m_p.on_auctions_started(starter, hand); }
	
		void on_bid_started ( PlayerId player ) override { m_p.on_bid_started(player); }

		Bid do_bid ( Auction previous ) override { return m_p.do_bid(previous); }

		void on_bid_done ( PlayerId player, Bid bid, Auction auction ) override { m_p.on_bid_done(player, bid, auction); }

		void on_auctions_done ( Auction auction ) override { m_p.on_auctions_done(auction); }

		void on_trick_started ( CardSet hand, PlayerId player ) override { m_p.on_trick_started(hand, player); }
	
		void on_turn_started ( PlayerId player ) override { m_p.on_bid_started(player); }
		
		Card play_turn ( CardList trick, CardSet hand, CardSet playable ) override { return m_p.play_turn(trick, hand, playable); }

		void on_turn_played ( PlayerId player, CardList trick ) override { m_p.on_turn_played(player, trick); }

		void on_trick_played ( CardList trick, PlayerId winner, array<int, 2> score ) override { m_p.on_trick_played(trick, winner, score); }

		void on_round_played ( array<CardList, 2> tricks, array<int, 2> round_score, int winner, array<int, 2> game_score ) override { m_p.on_round_played(tricks, round_score, winner, game_score); }

		void on_game_played ( array<int, 2> score ) override { m_p.on_game_played(score); }
		
	};
	
	unique_ptr<VirtualPlayer> m_p = nullptr;
	
	PlayerId m_id;
	
public:
	DynamicPlayer ( PlayerId i ): m_id(i) {}
	
	template <typename P, typename... Args>
	P& init(Args&&... args)
	{
		auto player = std::make_unique<PlayerWrapper<P>>(m_id, forward<Args>(args)...);
		P& result = player->m_p;
		m_p = move(player);
		return result;
	}

	void on_game_started () { m_p->on_game_started(); }

	void on_auctions_started ( PlayerId starter, CardSet hand ) { m_p->on_auctions_started(starter, hand); }
	
	void on_bid_started ( PlayerId player ) { m_p->on_bid_started(player); }

	Bid do_bid ( Auction previous ) { return m_p->do_bid(previous); }

	void on_bid_done ( PlayerId player, Bid bid, Auction auction ) { m_p->on_bid_done(player, bid, auction); }

	void on_auctions_done ( Auction auction ) { m_p->on_auctions_done(auction); }

	void on_trick_started ( CardSet hand, PlayerId player ) { m_p->on_trick_started(hand, player); }
	
	void on_turn_started ( PlayerId player ) { m_p->on_turn_started(player); }
	
	Card play_turn ( CardList trick, CardSet hand, CardSet playable ) { return m_p->play_turn(trick, hand, playable); }

	void on_turn_played ( PlayerId player, CardList trick ) { m_p->on_turn_played(player, trick); }

	void on_trick_played ( CardList trick, PlayerId winner, array<int, 2> score ) { m_p->on_trick_played(trick, winner, score); }

	void on_round_played ( array<CardList, 2> tricks, array<int, 2> round_score, int winner, array<int, 2> game_score ) { m_p->on_round_played(tricks, round_score, winner, game_score); }

	void on_game_played ( array<int, 2> score ) { m_p->on_game_played(score); }
	
};
