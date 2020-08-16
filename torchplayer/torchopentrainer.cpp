#include "torchopentrainer.hpp"
#include "card.hpp"
#include "game_info.hpp"
#include "playnn.hpp"

using namespace std;

struct TorchOpenTrainer::OpenInfo
{
	PlayNN net;
};

TorchOpenTrainer::TorchOpenTrainer(PlayerId id)
		: m_id{id}
		, m_info{make_shared<OpenInfo>()}
{}

TorchOpenTrainer::TorchOpenTrainer(PlayerId id, TorchOpenTrainer& shared)
		: m_id{id}
		, m_info{shared.m_info}
{}

void TorchOpenTrainer::on_game_started()
{}

void TorchOpenTrainer::on_auctions_started(std::array<int, 2>, CardSet, PlayerId)
{}

void TorchOpenTrainer::on_bid_started(Auction, PlayerId)
{}

Bid TorchOpenTrainer::do_bid(Auction prev)
{
	if (prev.value != 0) return Bid{0, Card::SPADES};
	return Bid();
}

void TorchOpenTrainer::on_bid_done(Bid, Auction)
{}

void TorchOpenTrainer::on_auctions_done(Auction)
{}

void TorchOpenTrainer::on_trick_started(std::array<int, 2>, PlayerId)
{}

void TorchOpenTrainer::on_turn_started(
		CardSet, std::array<int, 4>, CardList, PlayerId)
{}

Card TorchOpenTrainer::play_turn(CardSet my_hand, std::array<int, 4> hands_size,
		CardList trick, CardSet playable)
{
	return playable[0];
}

void TorchOpenTrainer::on_turn_played(CardSet, std::array<int, 4>, CardList)
{}

void TorchOpenTrainer::on_trick_played(CardList, PlayerId, std::array<int, 2>)
{}

void TorchOpenTrainer::on_round_played(
		std::array<CardList, 2>, std::array<int, 2>, int, std::array<int, 2>)
{}

void TorchOpenTrainer::on_game_played(std::array<int, 2>)
{}
