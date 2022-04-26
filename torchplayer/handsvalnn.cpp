#include <iostream>

#include "range.hpp"

#include "handsvalnn.hpp"

using namespace std;
using namespace torch;
using namespace torch::autograd;
using namespace torch::indexing;
using namespace torch::nn;

namespace {

static constexpr int LAYERS_SIZE[] = {HandsvalNNImpl::NB_INPUT_FEATURE,
		64,
		512,
		512,
		HandsvalNNImpl::NB_OUTPUT_FEATURES};

static inline uint8_t card_id(Card card, Suit trump, int arrangement)
{
	static constexpr int SHIFT[SUITE_ARRANG][Card::SUITS.size() - 1] =
			{{1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1}, {3, 1, 2}, {3, 2, 1}};
	uint8_t result = card.value().id();
	if (card.suit().id() < trump.id()) {
		result += SHIFT[arrangement][(card.suit().id()) >> 3] << 3;
	} else if (card.suit() > trump) {
		result += SHIFT[arrangement][((card.suit().id()) >> 3) - 1] << 3;
	}
	return result;
}

} // namespace

HandsvalNNImpl::HandsvalNNImpl()
		: SequentialImpl({
				// [NB_BATCH × LAYERS_SIZE[0] × SUITE_ARRANG × PlayerId::ALL.size()]
				{"conv1",
						Conv2d(Conv2dOptions(LAYERS_SIZE[0], LAYERS_SIZE[1], {1, PlayerId::ALL.size()})
										.padding({0, 0, 0, PlayerId::ALL.size() - 1})
										.padding_mode(kCircular))},
				// [NB_BATCH × LAYERS_SIZE[1] × SUITE_ARRANG × PlayerId::ALL.size()]
				{"relu1", LeakyReLU()},
				// [NB_BATCH × LAYERS_SIZE[1] × SUITE_ARRANG × PlayerId::ALL.size()]
				{"conv2",
						Conv2d(Conv2dOptions(LAYERS_SIZE[1], LAYERS_SIZE[2], {1, PlayerId::ALL.size()})
										.padding({0, 0, 0, PlayerId::ALL.size() - 1})
										.padding_mode(kCircular))},
				// [NB_BATCH × LAYERS_SIZE[2] × SUITE_ARRANG × PlayerId::ALL.size()]
				{"pool1", MaxPool2d(MaxPool2dOptions({SUITE_ARRANG, 2}).dilation({1, 2}))},
				// [NB_BATCH × LAYERS_SIZE[2] × 1 × Team::ALL.size()]
				{"flatten1", Flatten()},
				// [NB_BATCH × LAYERS_SIZE[2]*Team::ALL.size()]
				{"relu2", LeakyReLU()},
				// [NB_BATCH × LAYERS_SIZE[2]*Team::ALL.size()]
				{"full1", Linear(LinearOptions(LAYERS_SIZE[2] * Team::ALL.size(), LAYERS_SIZE[3]))},
				// [NB_BATCH × LAYERS_SIZE[3]]
				{"relu3", LeakyReLU()},
				// [NB_BATCH × LAYERS_SIZE[3]]
				{"full2", Linear(LinearOptions(LAYERS_SIZE[3], LAYERS_SIZE[4]))},
				// [NB_BATCH × LAYERS_SIZE[4]]
				{"sigmoid", Sigmoid()}
				// [NB_BATCH × LAYERS_SIZE[4]]
		})
{}

Tensor HandsvalNNImpl::tensorize(Suit trump, array<CardSet, 4> hands, CardList trick, PlayerId trick_starter)
{
	auto net_in = torch::empty({1, LAYERS_SIZE[0], SUITE_ARRANG, PlayerId::ALL.size()});
	for (auto arrangement: view::iota(0, SUITE_ARRANG)) {
		for (PlayerId player: PlayerId::ALL) {
			for (auto card: hands[player.id()]) {
				net_in[0][player.id()][card_id(card, trump, arrangement)] = 1.;
			}
		}
		for (auto player_rank: view::iota<int>(0, trick.size())) {
			net_in[0][(trick_starter + player_rank).id()][NB_CARDS + card_id(trick[player_rank], trump, arrangement)] =
					1.;
		}
		net_in[0][(trick_starter + trick.size()).id()][NB_DECK_FEATURES * NB_CARDS + 1] = 1.;
		// 		for (PlayerId player: PlayerId::ALL) {
		// 			net_in[0][player.id()][NB_DECK_FEATURES * NB_CARDS + 2] = needed_points[player.team().id()];
		// 		}
	}
	return net_in;
}

double HandsvalNNImpl::eval(Suit trump, array<CardSet, 4> hands, CardList trick, PlayerId trick_starter)
{
	return forward(tensorize(trump, hands, trick, trick_starter)).item<double>() * 162;
}
