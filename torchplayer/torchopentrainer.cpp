#include <iostream>
#include <vector>

#include "card.hpp"
#include "game_info.hpp"
#include "range.hpp"
#include "torchopentrainer.hpp"

using namespace std;
using namespace torch;
using namespace torch::indexing;

namespace {

static double eval(PlayNN& net, array<CardSet, 4> hands, array<Card, 4> played, array<CardSet, 2> won, Auction contract,
		PlayerId starter)
{
	auto net_in = torch::zeros({1, NB_PLAYER, PlayNN::NB_INPUT_FEATURE});
	for (PlayerId player: {SOUTH, EAST, NORTH, WEST}) {
		for (auto card: hands[player]) {
			net_in[0][player][card.id()] = 1.;
		}
		if (played[player] != Card()) { net_in[0][player][NB_CARDS + played[player].id()] = 1.; }
		for (auto card: won[player]) {
			net_in[0][player][2 * NB_CARDS + card.id()] = 1.;
		}
		if (contract.taker % 2 == player % 2) {
			net_in[0][player][PlayNN::NB_DECK_FEATURES * NB_CARDS + contract.value - 1] = 1.;
		}
		if (hands[player].contains(Card{contract.trump, Card::QUEEN})
				&& hands[player].contains(Card{contract.trump, Card::KING})) {
			net_in[0][0][PlayNN::NB_DECK_FEATURES * NB_CARDS + NB_CONTRACT] = 1.;
		}
		if (player == starter) { net_in[0][0][PlayNN::NB_DECK_FEATURES * NB_CARDS + NB_CONTRACT + 1] = 1.; }
	}
	return net.forward(net_in).item<double>() * Bid::VALUES[contract.value];
}

} // namespace

TorchOpenTrainer::TorchOpenTrainer(PlayerId id, OpenInfo& shared_info): m_id{id}, m_info{shared_info}
{}

void TorchOpenTrainer::on_game_started()
{}

void TorchOpenTrainer::on_auctions_started(std::array<int, 2>, CardSet hand, PlayerId starter)
{
	m_info.hand[m_id] = hand;
	m_info.played[m_id] = Card();
	m_info.won[m_id].clear();
	m_info.contract.value = 0;
	m_info.starter = starter;
}

void TorchOpenTrainer::on_bid_started(Auction, PlayerId)
{}

Bid TorchOpenTrainer::do_bid(Auction prev)
{
	NoGradGuard _;
	double best_expectation = 0;
	Bid best_bid{0};
	if (prev.value != 0) {
		best_expectation = eval(m_info.net, m_info.hand, array<Card, 4>(), m_info.won, prev, m_info.starter);
		if (m_id % 2 != prev.taker % 2) { best_expectation = -best_expectation; }
	}
	for (Suit trump: Card::SUITS) {
		for (uint8_t value: view::iota<uint8_t>(prev.value + 1, Bid::VALUES.size())) {
			auto expectation = eval(m_info.net, m_info.hand, array<Card, 4>(), m_info.won, prev, m_info.starter);
			if (expectation > best_expectation) {
				best_bid = {value, trump};
				best_expectation = expectation;
			}
		}
	}
	return best_bid;
}

void TorchOpenTrainer::on_bid_done(Bid, Auction)
{}

void TorchOpenTrainer::on_auctions_done(Auction contract)
{
	m_info.contract = contract;

	if (m_id) return;
	cout << NAMES[contract.taker] << " bids " << Bid::VALUES[contract.value] << " " << contract.trump << endl;
	cout << endl;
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
	double best_expectation = -300;
	Card play;
	for (auto card: playable) {
		auto hand = m_info.hand;
		hand[m_id].erase(card);
		auto played = m_info.played;
		played[m_id] = card;
		auto expectation = eval(m_info.net, hand, played, m_info.won, m_info.contract, m_info.starter);
		if (expectation > best_expectation) {
			play = card;
			best_expectation = expectation;
		}
	}
	m_info.hand[m_id].erase(play);
	m_info.played[m_id] = play;
	return play;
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

void TorchOpenTrainer::on_round_played(array<CardList, 2>, array<int, 2> score, int winner, array<int, 2> game_score)
{
	if (m_id) return;
	cout << "Round: " << NAMES[0] << "/" << NAMES[2] << (winner == 0 ? "*" : " ") << ": " << score[0] << ", ";
	cout << NAMES[1] << "/" << NAMES[3] << (winner == 1 ? "*" : " ") << ": " << score[1] << endl;
	cout << "Game:  " << NAMES[0] << "/" << NAMES[2] << ": " << game_score[0] << ", ";
	cout << NAMES[1] << "/" << NAMES[3] << ": " << game_score[1] << endl;
	cout << endl;
	cout << "   ==== " << endl;
	cout << endl;
	cout << endl;
}

void TorchOpenTrainer::on_game_played(std::array<int, 2> score)
{
	if (m_id) return;
	cout << "Game:  " << NAMES[0] << "/" << NAMES[2] << ": " << score[0] << ", " << NAMES[1] << "/" << NAMES[3] << ": "
		 << score[1] << endl;
	cout << endl;
	cout << endl;
	cout << "   =========" << endl;
	cout << endl;
	cout << endl;
}
