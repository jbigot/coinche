#include <iostream>
#include <vector>

#include "card.hpp"
#include "game_info.hpp"
#include "torchopentrainer.hpp"

using namespace std;
using namespace torch;
using namespace torch::indexing;

std::shared_ptr<TorchOpenTrainer::OpenInfo> TorchOpenTrainer::make_shared_info()
{
	return make_shared<OpenInfo>();
}

TorchOpenTrainer::TorchOpenTrainer(PlayerId id, std::shared_ptr<OpenInfo> shared_info)
		: m_id{id}
		, m_info{shared_info}
{}

void TorchOpenTrainer::on_game_started()
{}

void TorchOpenTrainer::on_auctions_started(
		std::array<int, 2>, CardSet hand, PlayerId)
{
	cerr << "TorchOpenTrainer::on_auctions_started("<<m_id<<")"<<endl;
	m_info->current_state[m_id] = torch::zeros({NB_FEATURE});
	for (auto card: hand) {
		m_info->current_state[m_id][card.id()] = 1;
	}
	cerr << m_info->current_state[m_id]<<endl;
}

void TorchOpenTrainer::on_bid_started(Auction, PlayerId)
{}

Bid TorchOpenTrainer::do_bid(Auction prev)
{
	cerr << "TorchOpenTrainer::do_bid"<<endl;
	if (prev.value != 0) return Bid{0, Card::SPADES};
	return Bid();
}

void TorchOpenTrainer::on_bid_done(Bid, Auction)
{}

void TorchOpenTrainer::on_auctions_done(Auction contract)
{
	cerr << "TorchOpenTrainer::on_auctions_done"<<endl;
	if (m_info->current_state[m_id][Card{contract.trump, Card::QUEEN}.id()]
							.item<double>()
					> 0
			&& m_info->current_state[m_id]
									[Card{contract.trump, Card::KING}.id()]
											.item<double>()
					   > 0) {
		m_info->current_state[m_id][NB_DECK_FEATURES * NB_CARDS] = 1;
	}
}

void TorchOpenTrainer::on_trick_started(std::array<int, 2>, PlayerId)
{}

void TorchOpenTrainer::on_turn_started(
		CardSet, std::array<int, 4>, CardList, PlayerId starter)
{
	cerr << "TorchOpenTrainer::on_turn_started("<<static_cast<int>(m_id)<<","<<static_cast<int>(starter)<<")"<<endl;
	cerr << m_info->current_state[starter]<<endl;
	m_info->current_state[starter][NB_DECK_FEATURES * NB_CARDS] = 1;
}

Card TorchOpenTrainer::play_turn(CardSet my_hand, std::array<int, 4> hands_size,
		CardList trick, CardSet playable)
{
	cerr << "pre"<<endl;
	for ( auto card: playable ) {
		m_info->current_state[m_id][card.id()] = 0;
		m_info->current_state[m_id][NB_CARDS * 2 + card.id()] = 1;
		auto net_in = torch::rand({1, NB_PLAYER, NB_FEATURE});
		for ( int ii=0; ii<NB_PLAYER; ++ii ) {
			cerr << "pre"<<endl;
			net_in = net_in.index_put_({0, ii, Slice()}, m_info->current_state[(ii+m_id)%NB_PLAYER]);
			cerr << "post"<<endl;
		}
		m_info->current_state[m_id][card.id()] = 1;
		m_info->current_state[m_id][NB_CARDS * 2 + card.id()] = 0;
	}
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
