#pragma once

#include <memory>

#include "player.hpp"
#include "playnn.hpp"

class TorchOpenTrainer: public Player
{
public:
	struct OpenInfo
	{
		std::vector<torch::Tensor> current_state;

		PlayNN net;

		OpenInfo(): current_state{4}
		{}
	};

private:
	static constexpr std::array<const char*, 4> NAMES = {
			"SOUTH", " EAST", "NORTH", " WEST"};

	static constexpr int PRINT_PERIOD = 1;

	PlayerId m_trick_starter;
	
	PlayerId m_id;

	int m_round_played = 0;

	std::shared_ptr<OpenInfo> m_info;

public:
	static std::shared_ptr<OpenInfo> make_shared_info();
	
	TorchOpenTrainer(PlayerId, std::shared_ptr<OpenInfo>);

	void on_game_started();

	void on_auctions_started(std::array<int, 2>, CardSet, PlayerId);

	void on_bid_started(Auction, PlayerId);

	Bid do_bid(Auction);

	void on_bid_done(Bid, Auction);

	void on_auctions_done(Auction);

	void on_trick_started(std::array<int, 2>, PlayerId);

	void on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId);

	Card play_turn(CardSet, std::array<int, 4>, CardList, CardSet playable);

	void on_turn_played(CardSet, std::array<int, 4>, CardList);

	void on_trick_played(CardList, PlayerId, std::array<int, 2>);

	void on_round_played(std::array<CardList, 2>, std::array<int, 2>, int,
			std::array<int, 2>);

	void on_game_played(std::array<int, 2>);
};
