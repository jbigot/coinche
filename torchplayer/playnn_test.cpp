
#include "playnn.hpp"

#include <iostream>

using namespace std;
using namespace torch;
using namespace torch::nn;

int main()
{
	static constexpr double INIT_EX[NB_PLAYER][PlayNNImpl::NB_INPUT_FEATURE] = {
			{1., 1., 1., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0.},
			{0., 0., 0., 1., 1., 1., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0.},
			{0., 0., 0., 0., 0., 0., 1., 1., 1., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0.},
			{0., 0., 0., 0., 0., 0., 0., 0., 0., 1., 1., 1., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0., 0.}};

	Tensor t = torch::empty({1, NB_PLAYER, PlayNNImpl::NB_INPUT_FEATURE});

	for (int pl = 0; pl < NB_PLAYER; ++pl) {
		for (int feat = 0; feat < PlayNNImpl::NB_INPUT_FEATURE; ++feat) {
			t[0][pl][feat] = INIT_EX[pl][feat];
		}
	}

	cout << "Pre NN, t = " << t << endl;

	PlayNN net;

	cout << "Post NN, t = " << t << endl;
}
