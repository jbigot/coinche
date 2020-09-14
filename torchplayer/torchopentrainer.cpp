#include <iostream>
#include <vector>

#include "card.hpp"
#include "game_info.hpp"
#include "range.hpp"
#include "torchopentrainer.hpp"

static constexpr double BET_SELECTIVITY = 40;
static constexpr double PLAY_SELECTIVITY = 40;

using namespace std;
using namespace torch;
using namespace torch::nn;
using namespace torch::indexing;

TorchOpenTrainer::TorchOpenTrainer(PlayerId id, OpenInfo& shared_info): Player(id), m_id{id}, m_info{shared_info} {}

void TorchOpenTrainer::on_game_started()
{
	m_info.batch = torch::data::Example<>{torch::empty({0, PlayerId::ALL.size(), PlayNNImpl::NB_INPUT_FEATURE}),
			torch::empty({0, PlayNNImpl::NB_OUTPUT_FEATURES})};
	if (m_id != PlayerId::SOUTH)
		return;
	// 	cout << Team::NS << ": 0, ";
	// 	cout << Team::EW << ": 0 " << flush;
}

void TorchOpenTrainer::on_auctions_started(std::array<int, 2>, CardSet hand, PlayerId starter)
{
	m_info.hand[m_id.id()] = hand;
	m_info.played[m_id.id()] = Card();
	m_info.won[m_id.team().id()].clear();
	if (m_id == starter) {
		m_info.contract.value = 0;
		m_info.starter = starter;
	}
}

void TorchOpenTrainer::on_bid_started(Auction, PlayerId) {}

Bid TorchOpenTrainer::do_bid(Auction prev)
{
	if (prev.value != 0) {
		return Bid();
	};
	NoGradGuard _;
	vector<Bid> bids;
	vector<double> expectations;
	for (Suit trump: Card::SUITS) {
		for (uint8_t value: view::iota<uint8_t>(prev.value + 1, Bid::VALUES.size())) {
			Auction proposed{{value, trump}, m_id};
			bids.push_back(proposed);
			expectations.push_back(
					m_info.net->eval(m_info.hand, array<Card, 4>(), m_info.won, proposed, m_info.starter));
			expectations.back() += 270;
			expectations.back() = pow(expectations.back(), BET_SELECTIVITY);
		}
	}
	discrete_distribution<size_t> bidder{expectations.begin(), expectations.end()};
	auto randval = bidder(m_rand);
	auto result = bids[randval];
	cout.precision(3);
	cout << m_id << ": " << right << setw(3) << Bid::VALUES[result.value] << " " << result.trump << " " << left
		 << setw(9) << (pow(expectations[randval], 1. / BET_SELECTIVITY) - 270) << " " << flush;
	return result;
}

void TorchOpenTrainer::on_bid_done(Bid new_bid, Auction contract)
{
	if (m_id != PlayerId::SOUTH)
		return;
	if (new_bid.value != contract.value)
		return;
	return;
	cout << contract.taker << " bids " << Bid::VALUES[contract.value] << " " << contract.trump << " " << endl;
}

void TorchOpenTrainer::on_auctions_done(Auction contract)
{
	m_info.hands_batch = torch::empty({32, PlayerId::ALL.size(), PlayNNImpl::NB_INPUT_FEATURE});
	m_info.contract = contract;

	if (m_id != PlayerId::SOUTH)
		return;
	// 	cout << endl;
}

void TorchOpenTrainer::on_trick_started(std::array<int, 2>, PlayerId starter)
{
	m_trick_starter = starter;
}

void TorchOpenTrainer::on_turn_started(CardSet, std::array<int, 4>, CardList, PlayerId starter)
{
	m_info.starter = starter;
}

Card TorchOpenTrainer::play_turn(CardSet my_hand, std::array<int, 4> hands_size, CardList trick, CardSet playable)
{
	NoGradGuard _;
	int turn_id = 31;
	for (auto sz: hands_size) {
		turn_id -= sz;
	}
	m_info.hands_batch.index_put_({turn_id, Slice(), Slice()},
			PlayNNImpl::tensorize(m_info.hand, m_info.played, m_info.won, m_info.contract, m_info.starter)[0]);

	vector<Card> choices;
	vector<double> expectations;
	for (auto card: playable) {
		auto hand = m_info.hand;
		hand[m_id.id()].erase(card);
		auto played = m_info.played;
		played[m_id.id()] = card;
		expectations.push_back(m_info.net->eval(hand, played, m_info.won, m_info.contract, m_info.starter));
		if (m_id.team().id() != m_info.contract.taker.team().id()) {
			expectations.back() = -expectations.back();
		}
		expectations.back() += 270;
		expectations.back() = pow(expectations.back(), PLAY_SELECTIVITY);
		choices.push_back(card);
	}
	discrete_distribution<size_t> bidder{expectations.begin(), expectations.end()};
	Card play = choices[bidder(m_rand)];
	m_info.hand[m_id.id()].erase(play);
	m_info.played[m_id.id()] = play;
	return play;
}

void TorchOpenTrainer::on_turn_played(CardSet hand, std::array<int, 4>, CardList trick)
{
	m_info.hand[m_id.id()] = hand;
	for (auto ii: view::iota(0ul, trick.size())) {
		m_info.played[(m_trick_starter + ii).id()] = trick[ii];
	}
}

void TorchOpenTrainer::on_trick_played(CardList trick, PlayerId winner, std::array<int, 2>)
{
	for (auto card: m_info.played) {
		m_info.won[winner.team().id()].insert(card);
	}
	for (auto ii: view::iota(0, 4)) {
		m_info.played[ii] = Card();
	}
	if (m_id != PlayerId::SOUTH)
		return;
	cout << "." << flush;
	return;
	for (unsigned ii: view::iota(0, 4)) {
		auto pp = m_trick_starter + ii;
		cout << pp;
		if (winner == pp)
			cout << "*";
		else
			cout << " ";
		cout << ": " << trick[ii] << "  ";
	}
	cout << endl;
}



void TorchOpenTrainer::on_round_played(array<CardList, 2>, array<int, 2> score, Team winner, array<int, 2> game_score)
{
	NoGradGuard _;
	if (m_id != PlayerId::SOUTH)
		return;
	m_info.hands_batch.index_put_({31, Slice(), Slice()},
			PlayNNImpl::tensorize(m_info.hand, m_info.played, m_info.won, m_info.contract, m_info.starter)[0]);
	auto target_val = (winner == m_info.contract.taker.team()) ? 1. : 0;
	Tensor target = torch::full({32, 1}, target_val);
	m_info.batch = {cat({m_info.batch.data.detach(), m_info.hands_batch.detach()}),
			cat({m_info.batch.target.detach(), target.detach()})};

	cout << " ";
	cout << Team::NS << (winner == Team::NS ? "*" : " ") << ": " << setw(3) << score[Team::NS.id()] << ", ";
	cout << Team::EW << (winner == Team::EW ? "*" : " ") << ": " << setw(3) << score[Team::EW.id()] << "  ";
	// 	auto expected = squeeze(m_info.net->forward(m_info.hands_batch.detach()));
	// 	cout.precision(4);
	// 	cout << " < " << left << setw(9) << expected[0].item<double>() << " [ " << left << setw(9)
	// 		 << min(expected).item<double>() << " | " << left << setw(9) << mean(expected).item<double>() << " | " <<
	// left
	// 		 << setw(9) << max(expected).item<double>() << " ] " << left << setw(9) << expected[31].item<double>() << "
	// >"; 	cout << " / " << target_val << "  "; 	cout.precision(2); 	cout << "=> " << left << setw(9) <<
	// binary_cross_entropy(expected.detach(), target.detach()).item<float>() << "  "; 	cout << "=> " << left << setw(9)
	// 		 << binary_cross_entropy(m_info.net->forward(m_info.batch.data.detach()), m_info.batch.target.detach())
	// 					.item<float>()
	// 		 << "  ";
	// 	if (abs(target_val - expected[31].item<double>()) < .2) {
	// 		cout << "GOOD ";
	// 		if (abs(target_val - expected[0].item<double>()) < .2) {
	// 			cout << "DOUBLEGOOD !! ";
	// 		}
	// 	}
	cout << endl;
	return;
	cout << "Round: " << Team::NS << (winner == Team::NS ? "*" : " ") << ": " << score[Team::NS.id()] << ", "
		 << Team::EW << (winner == Team::EW ? "*" : " ") << ": " << score[Team::EW.id()] << endl;
	cout << "Game:  " << Team::NS << ": " << game_score[Team::NS.id()] << ", " << Team::EW << ": "
		 << game_score[Team::EW.id()] << endl;
	cout << endl;
	cout << "   ==== " << endl;
	cout << endl;
	cout << endl;
}

void TorchOpenTrainer::on_game_played(std::array<int, 2> score)
{
	if (m_id != PlayerId::SOUTH)
		return;
	// 		cout << "\r                                                                    \r" << flush;
	return;
	cout << "Game:  " << Team::NS << ": " << score[Team::NS.id()] << ", " << Team::EW << ": " << score[Team::EW.id()]
		 << endl;
	cout << endl;
	cout << endl;
	cout << "   =========" << endl;
	cout << endl;
	cout << endl;
}
