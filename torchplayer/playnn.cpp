#include "playnn.hpp"
#include <iostream>

using namespace std;
using namespace torch;
using namespace torch::nn;

namespace {

static Tensor suite_rearranger()
{
	static constexpr int shift[SUITE_ARRANG][NB_SUITE] = {{0, 1, 2, 3},
			{0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2},
			{0, 3, 2, 1}};
	Tensor result = torch::zeros({SUITE_ARRANG, NB_FEATURE, NB_FEATURE});
	for (int arrangement = 0; arrangement < SUITE_ARRANG; ++arrangement) {
		for (int deck = 0; deck < NB_DECK_FEATURES; ++deck) {
			for (int suite = 0; suite < NB_SUITE; ++suite) {
				for (int card = 0; card < CARDS_PER_SUITE; ++card) {
					result[arrangement]
						  [card + NB_CARDS * deck + CARDS_PER_SUITE * suite]
						  [card + NB_CARDS * deck
								  + CARDS_PER_SUITE
											* shift[arrangement][suite]] = 1;
				}
			}
		}
		for (int ii = NB_DECK_FEATURES * NB_CARDS; ii < NB_FEATURE; ++ii) {
			result[arrangement][ii][ii] = 1;
		}
	}
	return result;
}

} // namespace

PlayNN::PlayNN()
		: // we'll do the re-arrangements by hand, so the kernel size is 1 in
		  // the arrangement dimension
		m_conv1{register_module("conv1",
				Conv2d(Conv2dOptions(NB_FEATURE, 256, {1, NB_PLAYER})))}
		, m_conv2{register_module(
				  "conv2", Conv2d(Conv2dOptions(256, 2048, {1, NB_PLAYER})))}
		, m_conv3{register_module(
				  "conv3", Conv2d(Conv2dOptions(2048, 2048, {1, NB_PLAYER})))}
		, m_team_max{register_module("team_max",
				  MaxPool1d(MaxPool1dOptions(2).stride(1).dilation(2)))}
		, m_team1{register_module(
				  "team1", Conv1d(Conv1dOptions(4096, 8192, 1)))}
		, m_team2{register_module(
				  "team2", Conv1d(Conv1dOptions(8192, 8192, 1)))}
		, m_team3{register_module("team3", Conv1d(Conv1dOptions(8192, 512, 1)))}
		, m_team4{register_module(
				  "team4", Conv1d(Conv1dOptions(512, NB_CONTRACT, 1)))}
{}

/**
 *
 * \param input a Tensor[NB_BATCH × NB_PLAYER × NB_FEATURE]
 * \return a Tensor[NB_BATCH × NB_TEAM × NB_CONTRACT]
 *
 * Input features:
 * - cards in hand: NB_CARDS
 * - cards won: NB_CARDS
 * - card played: NB_CARDS
 * - belote: 1
 * - hand starter: 1
 *
 * Output:
 * - Contract win probability
 */
Tensor PlayNN::forward(Tensor input)
{
	static Tensor rearranger = suite_rearranger();
	// rearranger is Tensor[SUITE_ARRANG × NB_FEATURE × NB_FEATURE]
	cerr << "rearranger is Tensor[NB_BATCH × SUITE_ARRANG × NB_FEATURE × "
			"NB_FEATURE]: "
		 << rearranger.sizes() << endl;
	// input is Tensor[NB_BATCH × NB_PLAYER × NB_FEATURE]
	input = unsqueeze(unsqueeze(input, 2), 2);
	// input is Tensor[NB_BATCH × NB_PLAYER × 1 × 1 × NB_FEATURE]
	cerr << "input is Tensor[NB_BATCH × NB_PLAYER × 1 × 1 × NB_FEATURE]: "
		 << input.sizes() << endl;
	input = matmul(input, rearranger);
	// input is Tensor[NB_BATCH × NB_PLAYER × SUITE_ARRANG × NB_FEATURE × 1]
	cerr << "input is Tensor[NB_BATCH × NB_PLAYER × SUITE_ARRANG × 1 × "
			"NB_FEATURE]: "
		 << input.sizes() << endl;
	input = squeeze(input, 3);
	// input is Tensor[NB_BATCH × NB_PLAYER × SUITE_ARRANG × NB_FEATURE]
	cerr << "input is Tensor[NB_BATCH × NB_PLAYER × SUITE_ARRANG × "
			"NB_FEATURE]: "
		 << input.sizes() << endl;
	input = transpose(input, 1, 3);
	// input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × NB_PLAYER]
	cerr << "input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × "
			"NB_PLAYER]: "
		 << input.sizes() << endl;
	input = cat({input, narrow(input, 3, 0, NB_PLAYER - 1)}, 3);
	// input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × 2*NB_PLAYER-1]
	cerr << "input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × "
			"2*NB_PLAYER-1]: "
		 << input.sizes() << endl;
	input = relu(m_conv1(input));
	// input is Tensor[NB_BATCH × 256 × SUITE_ARRANG × NB_PLAYER]
	cerr << "input is Tensor[NB_BATCH × 256 × SUITE_ARRANG × NB_PLAYER]: "
		 << input.sizes() << endl;
	input = cat({input, narrow(input, 3, 0, NB_PLAYER - 1)}, 3);
	// input is Tensor[NB_BATCH × 256 × SUITE_ARRANG × 2*NB_PLAYER-1]
	cerr << "input is Tensor[NB_BATCH × 256 × SUITE_ARRANG × 2*NB_PLAYER-1]: "
		 << input.sizes() << endl;
	input = relu(m_conv2(input));
	// input is Tensor[NB_BATCH × 2048 × SUITE_ARRANG × NB_PLAYER]
	cerr << "input is Tensor[NB_BATCH × 2048 × SUITE_ARRANG × NB_PLAYER]: "
		 << input.sizes() << endl;
	input = cat({input, narrow(input, 3, 0, NB_PLAYER - 1)}, 3);
	// input is Tensor[NB_BATCH × 2048 × SUITE_ARRANG × 2*NB_PLAYER-1]
	cerr << "input is Tensor[NB_BATCH × 2048 × SUITE_ARRANG × 2*NB_PLAYER-1]: "
		 << input.sizes() << endl;
	input = relu(m_conv3(input));
	// input is Tensor[NB_BATCH × 2048 × SUITE_ARRANG × NB_PLAYER]
	cerr << "input is Tensor[NB_BATCH × 2048 × SUITE_ARRANG × NB_PLAYER]: "
		 << input.sizes() << endl;
	input = cat({mean(input, 2), logsumexp(input, 2)}, 1);
	// input is Tensor[NB_BATCH × 4096 × NB_PLAYER]
	cerr << "input is Tensor[NB_BATCH × 4096 × NB_PLAYER]: " << input.sizes()
		 << endl;
	input = m_team_max(input);
	// input is Tensor[NB_BATCH × 4096 × NB_TEAM]
	cerr << "input is Tensor[NB_BATCH × 4096 × NB_TEAM]: " << input.sizes()
		 << endl;
	input = relu(m_team1(input));
	// input is Tensor[NB_BATCH × 8192 × NB_TEAM]
	cerr << "input is Tensor[NB_BATCH × 8192 × NB_TEAM]: " << input.sizes()
		 << endl;
	input = relu(m_team2(input));
	// input is Tensor[NB_BATCH × 8192 × NB_TEAM]
	cerr << "input is Tensor[NB_BATCH × 8192 × NB_TEAM]: " << input.sizes()
		 << endl;
	input = relu(m_team3(input));
	// input is Tensor[NB_BATCH × 512 × NB_TEAM]
	cerr << "input is Tensor[NB_BATCH × 512 × NB_TEAM]: " << input.sizes()
		 << endl;
	input = sigmoid(m_team4(input));
	// input is Tensor[NB_BATCH × NB_CONTRACT × NB_TEAM]
	cerr << "input is Tensor[NB_BATCH × NB_CONTRACT × NB_TEAM]: "
		 << input.sizes() << endl;
	return input;
}
