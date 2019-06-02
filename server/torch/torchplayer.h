#pragma once

#include <chrono>
#include <random>

#include <torch/torch.h>

#include "card.h"
#include "game_info.h"
#include "player.h"

using namespace std;
using namespace std::chrono;
using namespace torch;


class TorchPlayer:
	public Player
{
	nn::RNN m_auction_net;
	
	nn::RNN m_play_net;
	
public:
	TorchPlayer( PlayerId );

	void on_game_started();

	void on_auctions_started( PlayerId, CardSet );

	Bid do_bid( Auction prev );

	Card play_turn( CardList, CardSet, CardSet );

	void on_game_played( array<int, 2> );

};
