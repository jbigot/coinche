#pragma once

#include <torch/torch.h>

#ifdef PLAYNN_TEST

static constexpr auto CARDS_PER_SUITE = 3;
static constexpr auto NB_DECK_FEATURES = 2;
static constexpr auto NB_SINGLE_FEATURES = 2;

#else

static constexpr auto CARDS_PER_SUITE = 8;
/// cards in hand, cards won, card played
static constexpr auto NB_DECK_FEATURES = 3;
/// belote, hand starter, 30 random features
static constexpr auto NB_SINGLE_FEATURES = 32;

#endif

static constexpr auto NB_SUITE = 4;
static constexpr auto NB_CARDS = NB_SUITE * CARDS_PER_SUITE;
static constexpr auto NB_FEATURE =
		NB_DECK_FEATURES * NB_CARDS + NB_SINGLE_FEATURES;
static constexpr int fact(int n)
{
	return n < 2 ? n : n * fact(n - 1);
}
static constexpr auto SUITE_ARRANG = fact(NB_SUITE - 1);
static constexpr auto NB_TEAM = 2;
static constexpr auto NB_PLAYER = 2 * NB_TEAM;
static constexpr auto NB_CONTRACT =
		13; // 82 90 100 110 120 130 140 150 160 170 180 250 270

class PlayNN: public torch::nn::Module
{
  public:
	PlayNN();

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
	torch::Tensor forward(torch::Tensor input);

  private:
	torch::nn::Conv2d m_conv1;

	torch::nn::Conv2d m_conv2;

	torch::nn::Conv2d m_conv3;

	torch::nn::MaxPool1d m_team_max;

	torch::nn::Conv1d m_team1;

	torch::nn::Conv1d m_team2;

	torch::nn::Conv1d m_team3;

	torch::nn::Conv1d m_team4;
};
