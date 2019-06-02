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

		virtual void on_game_started() {}

		virtual void on_auctions_started( array<int, 2>, CardSet, PlayerId ) {}

		virtual void on_bid_started( Auction, PlayerId ) {}

		virtual Bid do_bid( Auction ) = 0;

		virtual void on_bid_done( Bid, Auction ) {}

		virtual void on_auctions_done( Auction ) {}

		virtual void on_trick_started( array<int, 2>, PlayerId ) {}

		virtual void on_turn_started( CardSet, array<int, 4>, CardList, PlayerId ) {}

		virtual Card play_turn( CardSet, array<int, 4>, CardList, CardSet ) = 0;

		virtual void on_turn_played( CardSet, array<int, 4>, CardList ) {}

		virtual void on_trick_played( CardList, PlayerId, array<int, 2> ) {}

		virtual void on_round_played( array<CardList, 2>, array<int, 2>, int, array<int, 2> ) {}

		virtual void on_game_played( array<int, 2> ) {}

	};

	template<class P>
	struct PlayerWrapper:
		VirtualPlayer
	{
		P m_p;

		template<typename... Args>
		PlayerWrapper( PlayerId id, Args&& ... args ): m_p( id, forward<Args>( args )... ) {}

		void on_game_started() override
		{
			m_p.on_game_started();
		}

		void on_auctions_started( array<int, 2> score, CardSet hand, PlayerId starter ) override
		{
			m_p.on_auctions_started( score, hand, starter );
		}

		void on_bid_started( Auction auction, PlayerId player ) override
		{
			m_p.on_bid_started( auction, player );
		}

		Bid do_bid( Auction auction ) override
		{
			return m_p.do_bid( auction );
		}

		void on_bid_done( Bid bid, Auction auction ) override
		{
			m_p.on_bid_done( bid, auction );
		}

		void on_auctions_done( Auction auction ) override
		{
			m_p.on_auctions_done( auction );
		}

		void on_trick_started( array<int, 2> score, PlayerId player ) override
		{
			m_p.on_trick_started( score, player );
		}

		void on_turn_started( CardSet my_hand, array<int, 4> hands_size, CardList trick, PlayerId player ) override
		{
			m_p.on_turn_started( my_hand, hands_size, trick, player );
		}

		Card play_turn( CardSet my_hand, array<int, 4> hands_size, CardList trick, CardSet playable ) override
		{
			return m_p.play_turn( my_hand, hands_size, trick, playable );
		}

		void on_turn_played( CardSet my_hand, array<int, 4> hands_size, CardList trick ) override
		{
			m_p.on_turn_played( my_hand, hands_size, trick );
		}

		void on_trick_played( CardList trick, PlayerId winner, array<int, 2> score ) override
		{
			m_p.on_trick_played( trick, winner, score );
		}

		void on_round_played( array<CardList, 2> tricks, array<int, 2> round_score, int winner, array<int, 2> game_score ) override
		{
			m_p.on_round_played( tricks, round_score, winner, game_score );
		}

		void on_game_played( array<int, 2> score ) override
		{
			m_p.on_game_played( score );
		}

	};

	unique_ptr<VirtualPlayer> m_p = nullptr;

	PlayerId m_id;

public:
	DynamicPlayer( PlayerId i ): m_id( i ) {}

	template <typename P, typename... Args>
	P& init( Args&& ... args )
	{
		auto player = std::make_unique<PlayerWrapper<P>>( m_id, forward<Args>( args )... );
		P& result = player->m_p;
		m_p = move( player );
		return result;
	}

	void on_game_started()
	{
		m_p->on_game_started();
	}

	void on_auctions_started( array<int, 2> game_score, CardSet hand, PlayerId starter )
	{
		m_p->on_auctions_started( game_score, hand, starter );
	}

	void on_bid_started( Auction current, PlayerId player )
	{
		m_p->on_bid_started( current, player );
	}

	Bid do_bid( Auction current )
	{
		return m_p->do_bid( current );
	}

	void on_bid_done( Bid bid, Auction auction )
	{
		m_p->on_bid_done( bid, auction );
	}

	void on_auctions_done( Auction auction )
	{
		m_p->on_auctions_done( auction );
	}

	void on_trick_started( array<int, 2> round_score, PlayerId player )
	{
		m_p->on_trick_started( round_score, player );
	}

	void on_turn_started( CardSet my_hand, array<int, 4> hands_size, CardList trick, PlayerId player )
	{
		m_p->on_turn_started( my_hand, hands_size, trick, player );
	}

	Card play_turn( CardSet my_hand, array<int, 4> hands_size, CardList trick, CardSet playable )
	{
		return m_p->play_turn( my_hand, hands_size, trick, playable );
	}

	void on_turn_played( CardSet my_hand, array<int, 4> hands_size, CardList trick )
	{
		m_p->on_turn_played( my_hand, hands_size, trick );
	}

	void on_trick_played( CardList trick, PlayerId winner, array<int, 2> score )
	{
		m_p->on_trick_played( trick, winner, score );
	}

	void on_round_played( array<CardList, 2> tricks, array<int, 2> round_score, int winner, array<int, 2> game_score )
	{
		m_p->on_round_played( tricks, round_score, winner, game_score );
	}

	void on_game_played( array<int, 2> score )
	{
		m_p->on_game_played( score );
	}

};
