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

static constexpr auto NB_SUBEPOCH = 100;
static constexpr auto VARIABILITY_MIN = .2;
static constexpr auto VARIABILITY_MAX = .2;
static constexpr auto VARIABILITY_HALFLIFE = NB_SUBEPOCH;
static constexpr double variability(double epoch)
{
	return VARIABILITY_MIN
		   + (VARIABILITY_MAX - VARIABILITY_MIN) * VARIABILITY_HALFLIFE / (epoch + VARIABILITY_HALFLIFE);
}


int main(int argc, char* argv[])
{
	TorchOpenTrainer::OpenInfo shared_info_;
	TorchOpenTrainer::OpenInfo& shared_info = shared_info_;
	Adam optimizer(shared_info.net->parameters());

	list<Example<>> samples;

	if (argc < 2 || string("--scratch") != argv[1]) {
		vector<Tensor> training_data;
		vector<Tensor> training_targets;
		load(shared_info.net, "net-checkpoint.pt");
		load(optimizer, "optimizer-checkpoint.pt");
		load(training_data, "training-data.pt");
		load(training_targets, "training-targets.pt");
		for (auto ii: view::iota<size_t>(0, training_data.size())) {
			samples.push_back({training_data[ii], training_targets[ii]});
		}
	}

	for (auto epoch = 1;; ++epoch) {

		{
			NoGradGuard _;
			// Play a game to generate training data
			Game g;
			g.player(SOUTH).init<TorchOpenTrainer>(shared_info);
			g.player(EAST).init<TorchOpenTrainer>(shared_info);
			g.player(NORTH).init<TorchOpenTrainer>(shared_info);
			g.player(WEST).init<TorchOpenTrainer>(shared_info);
			g.playGame();

			samples.push_front(shared_info.batch);
			while (samples.size() > NB_SUBEPOCH) {
				samples.pop_back();
			}
		}

		auto sample = 0;
		for (auto batch: samples) {
			// Train net
			shared_info.net->zero_grad();
			auto target = ((1 - variability(epoch)) * batch.target.detach()
						   + variability(epoch) * torch::rand(batch.target.sizes()))
								  .detach();
			auto predicted = shared_info.net->forward(batch.data.detach());
			auto loss = binary_cross_entropy(predicted, target);
			loss.backward();
			optimizer.step();

			{
				NoGradGuard _;
				// 				auto mse_loss_value = mse_loss(predicted.detach(), target.detach()).item<float>();

				if (sample == 0) {
					ofstream of("loss.csv", ios::ate | ios::app);
					of << epoch << " ; " << loss.item<float>();
					// 					of << " ; " << mse_loss_value ;
					of << endl;
				}

				cout.precision(4);
				cout << "[ " << setw(3) << (++sample) << "/ " << setw(4) << epoch << "]";
				cout << " loss BCE: " << left << setw(6) << loss.item<float>();
				// 				cout << ",  MSE: " << left << setw(6) << mse_loss_value;
				cout << endl;
			}
		}
		vector<Tensor> training_data;
		vector<Tensor> training_targets;
		for (const auto& one_example: samples) {
			training_data.push_back(one_example.data.detach());
			training_targets.push_back(one_example.target.detach());
		}
		save(shared_info.net, "net-checkpoint.pt");
		save(optimizer, "optimizer-checkpoint.pt");
		save(training_data, "training-data.pt");
		save(training_targets, "training-targets.pt");
	}
}
