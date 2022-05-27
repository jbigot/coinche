#pragma once

#include <torch/torch.h>

void gengames(torch::Tensor hand_batches, torch::Tensor expectations);

void gengames_nn(torch::Tensor hand_batches, torch::Tensor expectations, torch::jit::Module nn,
		torch::Device dev);

double eval_nn(long nb_rounds, torch::jit::script::Module& nn, torch::Device dev);

double eval_vs(long nb_rounds, torch::jit::script::Module nn1, torch::jit::script::Module nn2,
		torch::Device dev);
