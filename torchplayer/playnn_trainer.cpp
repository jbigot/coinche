#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <torch/torch.h>

#include "dynamic_player.hpp"
#include "game.hpp"
#include "range.hpp"
#include "torchopentrainer.hpp"

using namespace std;
using namespace torch;
using namespace torch::data;
using namespace torch::nn;
using namespace torch::optim;

static constexpr auto NB_SUBEPOCH = 1000;


int main(int argc, char* argv[])
{
	TorchOpenTrainer::OpenInfo shared_info_;
	TorchOpenTrainer::OpenInfo& shared_info = shared_info_;
	Adam optimizer(shared_info.net->parameters());

	list<Example<>> samples;

	if (argc < 2 || string("--scratch") != argv[1]) {
		load(shared_info.net, "net-checkpoint.pt");
		load(optimizer, "optimizer-checkpoint.pt");
	}

	for (auto epoch = 1;; ++epoch) {

		// Play a game to generate training data
		Game g;
		g.player(SOUTH).init<TorchOpenTrainer>(shared_info);
		g.player(EAST).init<TorchOpenTrainer>(shared_info);
		g.player(NORTH).init<TorchOpenTrainer>(shared_info);
		g.player(WEST).init<TorchOpenTrainer>(shared_info);
		g.playGame();

		samples.push_front(shared_info.batch);
		if (samples.size() > 1000)
			samples.pop_back();

		auto sample = 0;
		for (auto batch: samples) {
			// Train net
			shared_info.net->zero_grad();
			double variability = 200. / (epoch + 999.);
			auto target = ((1 - variability) * batch.target.detach() + variability * torch::rand(batch.target.sizes()))
								  .detach();
			auto actual = shared_info.net->forward(batch.data.detach());
			auto loss = binary_cross_entropy(actual, target);
			loss.backward();
			optimizer.step();

			auto mse_loss_value = mse_loss(actual.detach(), target.detach()).item<float>();

			if (sample == 0) {
				ofstream of("loss.csv", ios::ate | ios::app);
				of << epoch << " ; " << loss.item<float>() << " ; " << mse_loss_value << endl;
			}

			cout << "[" << epoch << "/" << (++sample) << "] loss BCE: " << loss.item<float>()
				 << ",\tMSE: " << mse_loss_value << endl;
		}
		save(shared_info.net, "net-checkpoint.pt");
		save(optimizer, "optimizer-checkpoint.pt");
	}
}
