#include "playnn.hpp"

#include <iostream>

using namespace std;
using namespace torch;
using namespace torch::indexing;
using namespace torch::nn;

namespace {

static Tensor suite_rearranger()
{
	static constexpr int shift[SUITE_ARRANG][Card::SUITS.size()] =
			{{0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1}};
	Tensor result = torch::zeros({SUITE_ARRANG, PlayNNImpl::NB_INPUT_FEATURE, PlayNNImpl::NB_INPUT_FEATURE});
	for (int arrangement = 0; arrangement < SUITE_ARRANG; ++arrangement) {
		for (int deck = 0; deck < PlayNNImpl::NB_DECK_FEATURES; ++deck) {
			for (int suite = 0; suite < Card::SUITS.size(); ++suite) {
				for (int card = 0; card < Card::VALUES.size(); ++card) {
					result[arrangement][card + NB_CARDS * deck + Card::VALUES.size() * suite]
						  [card + NB_CARDS * deck + Card::VALUES.size() * shift[arrangement][suite]] = 1;
				}
			}
		}
		for (int ii = PlayNNImpl::NB_DECK_FEATURES * NB_CARDS; ii < PlayNNImpl::NB_INPUT_FEATURE; ++ii) {
			result[arrangement][ii][ii] = 1;
		}
	}
	return result;
}

static constexpr int LAYER_SIZE[] = {1024, 1024, 512, 1024, 1024, 512, 1024, 1024};

static void random_weight_initialize(Module& m)
{
	NoGradGuard _;
	if (auto* ll = m.as<Linear>()) {
		init::xavier_uniform_(ll->weight);
		init::uniform_(ll->bias);
	} else if (auto* c1d = m.as<Conv1d>()) {
		init::xavier_uniform_(c1d->weight);
		init::uniform_(c1d->bias);
	} else if (auto* c2d = m.as<Conv2d>()) {
		init::xavier_uniform_(c2d->weight);
		init::uniform_(c2d->bias);
	} else if (auto* mp1d = m.as<MaxPool1d>()) {
	} else if (auto* mp1d = m.as<PlayNNImpl>()) {
	} else {
		cerr << "ERROR, unknown Module type! " << m.name() << endl;
	}
}

} // namespace



PlayNNImpl::PlayNNImpl()
		: // we'll do the re-arrangements by hand, so the kernel size is 1 in
		// the arrangement dimension
		m_conv1{register_module("conv1", Conv2d(Conv2dOptions(NB_INPUT_FEATURE, LAYER_SIZE[0], {1, PlayerId::ALL.size()})))}
		, m_conv2{register_module("conv2", Conv2d(Conv2dOptions(LAYER_SIZE[0], LAYER_SIZE[1], {1, PlayerId::ALL.size()})))}
		, m_conv3{register_module("conv3", Conv2d(Conv2dOptions(LAYER_SIZE[1], LAYER_SIZE[2], {1, PlayerId::ALL.size()})))}
		, m_team_max{register_module("team_max", MaxPool1d(MaxPool1dOptions(2).stride(1).dilation(2)))}
		, m_team1{register_module("team1", Conv1d(Conv1dOptions(2 * LAYER_SIZE[2], LAYER_SIZE[3], 1)))}
		, m_team2{register_module("team2", Conv1d(Conv1dOptions(LAYER_SIZE[3], LAYER_SIZE[4], 1)))}
		, m_team3{register_module("team3", Conv1d(Conv1dOptions(LAYER_SIZE[4], LAYER_SIZE[5], 1)))}
		, m_full1{register_module("full1", Linear(LinearOptions(LAYER_SIZE[5], LAYER_SIZE[6])))}
		, m_full2{register_module("full2", Linear(LinearOptions(LAYER_SIZE[6], LAYER_SIZE[7])))}
		, m_full3{register_module("full3", Linear(LinearOptions(LAYER_SIZE[7], NB_OUTPUT_FEATURES)))}
{
		apply(random_weight_initialize);
}

Tensor PlayNNImpl::forward(Tensor input)
{
	// input is Tensor[NB_BATCH × PlayerId::ALL.size() × NB_FEATURE]
	input = unsqueeze(unsqueeze(input, 2), 2);
	// input is Tensor[NB_BATCH × PlayerId::ALL.size() × 1 × 1 × NB_FEATURE]
	static Tensor rearranger = suite_rearranger();
	// rearranger is Tensor[SUITE_ARRANG × NB_FEATURE × NB_FEATURE]
	input = matmul(input, rearranger);
	// input is Tensor[NB_BATCH × PlayerId::ALL.size() × SUITE_ARRANG × NB_FEATURE × 1]
	input = squeeze(input, 3);
	// input is Tensor[NB_BATCH × PlayerId::ALL.size() × SUITE_ARRANG × NB_FEATURE]
	input = transpose(input, 1, 3);
	// input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × PlayerId::ALL.size()]
	input = cat({input, narrow(input, 3, 0, PlayerId::ALL.size() - 1)}, 3);
	// input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × 2*PlayerId::ALL.size()-1]
	input = leaky_relu(m_conv1(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[0] × SUITE_ARRANG × PlayerId::ALL.size()]
	input = cat({input, narrow(input, 3, 0, PlayerId::ALL.size() - 1)}, 3);
	// input is Tensor[NB_BATCH × LAYER_SIZE[0] × SUITE_ARRANG × 2*PlayerId::ALL.size()-1]
	input = leaky_relu(m_conv2(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[1] × SUITE_ARRANG × PlayerId::ALL.size()]
	input = cat({input, narrow(input, 3, 0, PlayerId::ALL.size() - 1)}, 3);
	// input is Tensor[NB_BATCH × LAYER_SIZE[1] × SUITE_ARRANG × 2*PlayerId::ALL.size()-1]
	input = leaky_relu(m_conv3(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[2] × SUITE_ARRANG × PlayerId::ALL.size()]
	input = cat({mean(input, 2), logsumexp(input, 2)}, 1);
	// input is Tensor[NB_BATCH × 2*LAYER_SIZE[2] × PlayerId::ALL.size()]
	input = m_team_max(input);
	// input is Tensor[NB_BATCH × 2*LAYER_SIZE[2] × NB_TEAM]
	input = leaky_relu(m_team1(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[3] × NB_TEAM]
	input = leaky_relu(m_team2(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[4] × NB_TEAM]
	input = m_team3(input);
	// input is Tensor[NB_BATCH × LAYER_SIZE[5] × NB_TEAM]
	input = leaky_relu(input.select(2, 0) - input.select(2, 1));
	// input is Tensor[NB_BATCH × LAYER_SIZE[5]]
	input = leaky_relu(m_full1(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[6]]
	input = leaky_relu(m_full2(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[7]]
	input = sigmoid(m_full3(input));
	// input is Tensor[NB_BATCH × NB_OUTPUT_FEATURES]
	return input;
}

Tensor PlayNNImpl::tensorize(
		array<CardSet, 4> hands, array<Card, 4> played, array<CardSet, 2> won, Auction contract, PlayerId starter)
{
	auto net_in = torch::zeros({1, PlayerId::ALL.size(), NB_INPUT_FEATURE});
	for (PlayerId player: {SOUTH, EAST, NORTH, WEST}) {
		PlayerId net_player = player - contract.taker.id();
		for (auto s: Card::SUITS) {
			for (auto v: Card::VALUES) {
				if (hands[player.id()].contains(Card{s, v})) {
					if (s.id() < contract.trump.id()) {
						net_in[0][net_player.id()][s.id() + v.id()] = 1.;
					} else if (s == contract.trump) {
						net_in[0][net_player.id()][v.id()] = 1.;
					} else {
						net_in[0][net_player.id()][s.id() - 8 + v.id()] = 1.;
					}
				}
			}
		}
		for (auto card: hands[player.id()]) {
			net_in[0][net_player.id()][card.id()] = 1.;
		}
		if (played[player.id()] != Card()) {
			net_in[0][net_player.id()][NB_CARDS + played[player.id()]] = 1.;
		}
		for (auto card: won[player.id()]) {
			net_in[0][net_player.id()][2 * NB_CARDS + card.id()] = 1.;
		}
		if (hands[player.id()].contains(Card{contract.trump, Card::QUEEN})
				&& hands[player.id()].contains(Card{contract.trump, Card::KING})) {
			net_in[0][net_player.id()][NB_DECK_FEATURES * NB_CARDS] = 1.;
		}
		if (player == starter) {
			net_in[0][net_player.id()][NB_DECK_FEATURES * NB_CARDS + 1] = 1.;
		}
		if (contract.taker.team() == player.team()) {
			net_in[0][net_player.id()][NB_DECK_FEATURES * NB_CARDS + 2] = Bid::VALUES[contract.value] / 162.;
		} else {
			net_in[0][net_player.id()][NB_DECK_FEATURES * NB_CARDS + 2] = (162.-Bid::VALUES[contract.value]) / 162.;
		}
		net_in.index_put_({0, net_player.id(), Slice(NB_DECK_FEATURES * NB_CARDS + 3)},
				.2 * torch::rand({1, 1, NB_SINGLE_FEATURES - 3}) - .1);
	}
	return net_in;
}


double PlayNNImpl::eval(
		array<CardSet, 4> hands, array<Card, 4> played, array<CardSet, 2> won, Auction contract, PlayerId starter)
{
	return (forward(tensorize(hands, played, won, contract, starter)).item<double>() * 2 - 1)
		   * Bid::VALUES[contract.value];
}
