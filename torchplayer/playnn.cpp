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
	Tensor result = torch::zeros(
			{SUITE_ARRANG, PlayNN::NB_INPUT_FEATURE, PlayNN::NB_INPUT_FEATURE});
	for (int arrangement = 0; arrangement < SUITE_ARRANG; ++arrangement) {
		for (int deck = 0; deck < PlayNN::NB_DECK_FEATURES; ++deck) {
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
		for (int ii = PlayNN::NB_DECK_FEATURES * NB_CARDS;
				ii < PlayNN::NB_INPUT_FEATURE; ++ii) {
			result[arrangement][ii][ii] = 1;
		}
	}
	return result;
}

static constexpr int LAYER_SIZE[] = {
		1024, 1024, 512, 1024, 1024, 512, 1024, 1024};


} // namespace



PlayNN::PlayNN()
		: // we'll do the re-arrangements by hand, so the kernel size is 1 in
		// the arrangement dimension
		m_conv1{register_module(
				"conv1", Conv2d(Conv2dOptions(NB_INPUT_FEATURE, LAYER_SIZE[0],
								 {1, NB_PLAYER})))}
		, m_conv2{register_module(
				  "conv2", Conv2d(Conv2dOptions(LAYER_SIZE[0], LAYER_SIZE[1],
								   {1, NB_PLAYER})))}
		, m_conv3{register_module(
				  "conv3", Conv2d(Conv2dOptions(LAYER_SIZE[1], LAYER_SIZE[2],
								   {1, NB_PLAYER})))}
		, m_team_max{register_module("team_max",
				  MaxPool1d(MaxPool1dOptions(2).stride(1).dilation(2)))}
		, m_team1{register_module("team1",
				  Conv1d(Conv1dOptions(2 * LAYER_SIZE[2], LAYER_SIZE[3], 1)))}
		, m_team2{register_module("team2",
				  Conv1d(Conv1dOptions(LAYER_SIZE[3], LAYER_SIZE[4], 1)))}
		, m_team3{register_module("team3",
				  Conv1d(Conv1dOptions(LAYER_SIZE[4], LAYER_SIZE[5], 1)))}
		, m_full1{register_module("team4",
				  Linear(LinearOptions(2 * LAYER_SIZE[5], LAYER_SIZE[6])))}
		, m_full2{register_module(
				  "team4", Linear(LinearOptions(LAYER_SIZE[6], LAYER_SIZE[7])))}
		, m_full3{register_module("team4",
				  Linear(LinearOptions(LAYER_SIZE[7], NB_OUTPUT_FEATURES)))}
{}

Tensor PlayNN::forward(Tensor input)
{
	static Tensor rearranger = suite_rearranger();
	// rearranger is Tensor[SUITE_ARRANG × NB_FEATURE × NB_FEATURE]
	// input is Tensor[NB_BATCH × NB_PLAYER × NB_FEATURE]
	input = unsqueeze(unsqueeze(input, 2), 2);
	// input is Tensor[NB_BATCH × NB_PLAYER × 1 × 1 × NB_FEATURE]
	input = matmul(input, rearranger);
	// input is Tensor[NB_BATCH × NB_PLAYER × SUITE_ARRANG × NB_FEATURE × 1]
	input = squeeze(input, 3);
	// input is Tensor[NB_BATCH × NB_PLAYER × SUITE_ARRANG × NB_FEATURE]
	input = transpose(input, 1, 3);
	// input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × NB_PLAYER]
	input = cat({input, narrow(input, 3, 0, NB_PLAYER - 1)}, 3);
	// input is Tensor[NB_BATCH × NB_FEATURE × SUITE_ARRANG × 2*NB_PLAYER-1]
	input = relu(m_conv1(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[0] × SUITE_ARRANG × NB_PLAYER]
	input = cat({input, narrow(input, 3, 0, NB_PLAYER - 1)}, 3);
	// input is Tensor[NB_BATCH × LAYER_SIZE[0] × SUITE_ARRANG × 2*NB_PLAYER-1]
	input = relu(m_conv2(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[1] × SUITE_ARRANG × NB_PLAYER]
	input = cat({input, narrow(input, 3, 0, NB_PLAYER - 1)}, 3);
	// input is Tensor[NB_BATCH × LAYER_SIZE[1] × SUITE_ARRANG × 2*NB_PLAYER-1]
	input = relu(m_conv3(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[2] × SUITE_ARRANG × NB_PLAYER]
	input = cat({mean(input, 2), logsumexp(input, 2)}, 1);
	// input is Tensor[NB_BATCH × 2*LAYER_SIZE[2] × NB_PLAYER]
	input = m_team_max(input);
	// input is Tensor[NB_BATCH × 2*LAYER_SIZE[2] × NB_TEAM]
	input = relu(m_team1(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[3] × NB_TEAM]
	input = relu(m_team2(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[4] × NB_TEAM]
	input = relu(m_team3(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[5] × NB_TEAM]
	input = cat({mean(input, 2), logsumexp(input, 2)}, 1);
	// input is Tensor[NB_BATCH × 2*LAYER_SIZE[5]]
	input = relu(m_full1(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[6]]
	input = relu(m_full2(input));
	// input is Tensor[NB_BATCH × LAYER_SIZE[7]]
	input = tanh(m_full3(input));
	// input is Tensor[NB_BATCH × NB_OUTPUT_FEATURES]
	return input;
}
