#include <iostream>
#include <vector>

#include "card.hpp"
#include "game_info.hpp"
#include "range.hpp"
#include "torchopentrainer.hpp"

using namespace std;
using namespace torch;
using namespace torch::nn;
using namespace torch::indexing;

TorchOpenTrainer::TorchOpenTrainer(PlayerId id, OpenInfo& shared_info): m_id{id}, m_info{shared_info} {}

void TorchOpenTrainer::on_game_started()
{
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
		m_info.batch = torch::data::Example<>{torch::empty({0, NB_PLAYER, PlayNNImpl::NB_INPUT_FEATURE}),
				torch::empty({0, PlayNNImpl::NB_OUTPUT_FEATURES})};
	}
}

void TorchOpenTrainer::on_bid_started(Auction, PlayerId) {}

Bid TorchOpenTrainer::do_bid(Auction prev)
{
	static uniform_int_distribution suiter(0, 3);
	static std::discrete_distribution<uint8_t>
			bidder{510, 155, 158, 100, 50.0, 19.5, 5.93, 1.41, 0.264, 0.01, 0.01, 0.01, 0.01, 0.01};
	// 	static uniform_int_distribution<uint8_t> bidder(0, Bid::VALUES.size() - 1);
	if (prev.value)
		return {0, Card::SPADES};
	return {bidder(m_rand), Card::SUITS[suiter(m_rand)]};
	NoGradGuard _;
	double best_expectation = -300;
	Bid best_bid{0};
	if (prev.value != 0) {
		best_expectation = m_info.net->eval(m_info.hand, array<Card, 4>(), m_info.won, prev, m_info.starter);
		if (m_id.team() != prev.taker.team()) {
			best_expectation = -best_expectation;
		}
	}
	for (Suit trump: Card::SUITS) {
		for (uint8_t value: view::iota<uint8_t>(prev.value + 1, Bid::VALUES.size())) {
			Auction proposed{{value, trump}, m_id};
			auto expectation = m_info.net->eval(m_info.hand, array<Card, 4>(), m_info.won, proposed, m_info.starter);
			// 			cout << "   " << NAMES[m_id] << ": " << Bid::VALUES[value] << " " << trump << " => " <<
			// expectation
			// << endl;
			if (expectation > best_expectation) {
				best_bid = proposed;
				best_expectation = expectation;
			}
		}
	}
	return best_bid;
}

void TorchOpenTrainer::on_bid_done(Bid new_bid, Auction contract)
{
	if (m_id != PlayerId::SOUTH)
		return;
	if (new_bid.value != contract.value)
		return;
	cout << "\r" << contract.taker << ": " << Bid::VALUES[contract.value] << " " << contract.trump << " " << flush;
	return;
	cout << contract.taker << " bids " << Bid::VALUES[contract.value] << " " << contract.trump << " " << endl;
}

void TorchOpenTrainer::on_auctions_done(Auction contract)
{
	m_info.hands_batch = torch::empty({32, NB_PLAYER, PlayNNImpl::NB_INPUT_FEATURE});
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
	int turn_id = 31;
	for (auto sz: hands_size) {
		turn_id -= sz;
	}
	m_info.hands_batch.index_put_({turn_id, Slice(), Slice()},
			PlayNNImpl::tensorize(m_info.hand, m_info.played, m_info.won, m_info.contract, m_info.starter)[0]);

	double best_expectation = -300;
	Card play;
	for (auto card: playable) {
		auto hand = m_info.hand;
		hand[m_id.id()].erase(card);
		auto played = m_info.played;
		played[m_id.id()] = card;
		auto expectation = m_info.net->eval(hand, played, m_info.won, m_info.contract, m_info.starter);
		if (m_id.team().id() != m_info.contract.taker.team().id()) {
			expectation = -expectation;
		}
		if (expectation > best_expectation) {
			play = card;
			best_expectation = expectation;
		}
	}
	// 	cout << " <" << best_expectation << "> ";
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
	m_info.hands_batch.index_put_({31, Slice(), Slice()},
			PlayNNImpl::tensorize(m_info.hand, m_info.played, m_info.won, m_info.contract, m_info.starter)[0]);
	auto target_val = (winner == m_info.contract.taker.team()) ? 1 : 0;
	Tensor target = torch::full({32, 1}, target_val);
	m_info.batch = {cat({m_info.batch.data, m_info.hands_batch}, 0), cat({m_info.batch.target, target}, 0)};

	if (m_id != PlayerId::SOUTH)
		return;
	cout << "\t ";
	cout << Team::NS << (winner == Team::NS ? "*" : " ") << ": " << score[Team::NS.id()] << ", ";
	cout << Team::EW << (winner == Team::EW ? "*" : " ") << ": " << score[Team::EW.id()] << " " << flush;
	cout << "\t" << target_val;
	auto expected = squeeze(m_info.net->forward(m_info.hands_batch.detach()));
	cout << " / <" << expected[0].item<double>() << "[" << min(expected).item<double>() << "|"
		 << mean(expected).item<double>() << "|" << max(expected).item<double>() << "]" << expected[31].item<double>()
		 << ">\t";
	if (abs(target_val - expected[31].item<double>()) < .2) {
		cout << "GOOD ";
		if (abs(target_val - expected[0].item<double>()) < .2) {
			cout << "DOUBLEGOOD !! ";
		}
	}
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
