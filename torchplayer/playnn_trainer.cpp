#include <iostream>

#include <torch/torch.h>

#include "dynamic_player.hpp"
#include "game.hpp"
#include "range.hpp"
#include "torchopentrainer.hpp"

using namespace std;
using namespace torch;
using namespace torch::nn;
using namespace torch::optim;

int main()
{
	TorchOpenTrainer::OpenInfo shared_info_;
	TorchOpenTrainer::OpenInfo& shared_info = shared_info_;
	Adam optimizer(shared_info.net->parameters());

	for ( auto epoch=0;; ++epoch ) {
		// Play a game to generate training data
		Game g;
		g.player(SOUTH).init<TorchOpenTrainer>(shared_info);
		g.player(EAST).init<TorchOpenTrainer>(shared_info);
		g.player(NORTH).init<TorchOpenTrainer>(shared_info);
		g.player(WEST).init<TorchOpenTrainer>(shared_info);
		g.playGame();
		
		// Train net
		cout << "loss:";
		for ( auto ii: view::iota(0, (10 / (epoch+1)) + 1) ) {
			shared_info.net->zero_grad();
			auto target = shared_info.batch.target.detach();
			auto actual = shared_info.net->forward(shared_info.batch.data.detach());
			auto loss = binary_cross_entropy(actual, target);
			loss.backward();
			optimizer.step();
// 			{
// 				NoGradGuard _;
// 				cout << " diff: "<<squeeze((target.detach()-actual.detach()).square());
// 			}
			cout << "  "<<loss.item<float>()<<", "<<mse_loss(actual.detach(), target.detach()).item<float>()<<flush;
			if ( ii > 0 && loss.item<float>() < 0.04 ) break;
		}
		cout << endl;
	}
}
