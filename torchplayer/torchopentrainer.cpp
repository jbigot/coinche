#include <iostream>
#include <vector>

#include "card.hpp"
#include "game_info.hpp"
#include "range.hpp"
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
	m_info->current_state[m_id] = torch::zeros({NB_FEATURE});
	for (auto card: hand) {
		m_info->current_state[m_id][card.id()] = 1;
	}
}

void TorchOpenTrainer::on_bid_started(Auction, PlayerId)
{}

Bid TorchOpenTrainer::do_bid(Auction prev)
{
	if (prev.value == 0) return Bid{1, Card::SPADES};
	return Bid();
}

void TorchOpenTrainer::on_bid_done(Bid, Auction)
{}

void TorchOpenTrainer::on_auctions_done(Auction contract)
{
	if (m_info->current_state[m_id][Card{contract.trump, Card::QUEEN}.id()]
							.item<double>()
					> 0
			&& m_info->current_state[m_id]
									[Card{contract.trump, Card::KING}.id()]
											.item<double>()
					   > 0) {
		m_info->current_state[m_id][NB_DECK_FEATURES * NB_CARDS] = 1;
	}
	
	
	if (m_id) return;
	cout << NAMES[contract.taker] << " bids " << Bid::VALUES[contract.value]
		 << " " << contract.trump << endl;
	cout << endl;
}

void TorchOpenTrainer::on_trick_started(std::array<int, 2>, PlayerId starter)
{
	m_trick_starter = starter;
}

void TorchOpenTrainer::on_turn_started(
		CardSet, std::array<int, 4>, CardList, PlayerId starter)
{
	m_info->current_state[starter][NB_DECK_FEATURES * NB_CARDS] = 1;
}



Card TorchOpenTrainer::play_turn(CardSet my_hand, std::array<int, 4> hands_size,
		CardList trick, CardSet playable)
{
	for ( auto card: playable ) {
		m_info->current_state[m_id][card.id()] = 0;
		m_info->current_state[m_id][NB_CARDS * 2 + card.id()] = 1;
		auto net_in = torch::rand({1, NB_PLAYER, NB_FEATURE});
		for ( int ii=0; ii<NB_PLAYER; ++ii ) {
			NoGradGuard _;
			net_in = net_in.index_put_({0, ii, Slice()}, m_info->current_state[(ii+m_id)%NB_PLAYER]);
			auto net_out = m_info->net.forward(net_in);
		}
		m_info->current_state[m_id][card.id()] = 1;
		m_info->current_state[m_id][NB_CARDS * 2 + card.id()] = 0;
	}
	return playable[0];
}

void TorchOpenTrainer::on_turn_played(CardSet, std::array<int, 4>, CardList)
{}

void TorchOpenTrainer::on_trick_played(CardList trick, PlayerId winner, std::array<int, 2>)
{
	if (m_id) return;
	for (unsigned ii: view::iota(0, 4)) {
		int pp = (ii + m_trick_starter) % 4;
		cout << NAMES[pp];
		if (winner == pp)
			cout << "*";
		else
			cout << " ";
		cout << ": " << trick[ii] << "  ";
	}
	cout << endl;
}

void TorchOpenTrainer::on_round_played(array<CardList, 2>,
		array<int, 2> score, int winner, array<int, 2> game_score)
{
	if (m_id) return;
	cout << "Round: " << NAMES[0] << "/" << NAMES[2]
		 << (winner == 0 ? "*" : " ") << ": " << score[0] << ", ";
	cout << NAMES[1] << "/" << NAMES[3] << (winner == 1 ? "*" : " ") << ": "
		 << score[1] << endl;
	cout << "Game:  " << NAMES[0] << "/" << NAMES[2] << ": " << game_score[0]
		 << ", ";
	cout << NAMES[1] << "/" << NAMES[3] << ": " << game_score[1] << endl;
	cout << endl;
	cout << "   ==== " << endl;
	cout << endl;
	cout << endl;
}

void TorchOpenTrainer::on_game_played(std::array<int, 2> score)
{
	if (m_id) return;
	cout << "Game:  " << NAMES[0] << "/" << NAMES[2] << ": " << score[0] << ", "
		 << NAMES[1] << "/" << NAMES[3] << ": " << score[1] << endl;
	cout << endl;
	cout << endl;
	cout << "   =========" << endl;
	cout << endl;
	cout << endl;
}
