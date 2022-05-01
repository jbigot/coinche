#pragma once

#include <torch/torch.h>

void gengames(torch::Tensor hand_batches, torch::Tensor expectations);

void gengames_nn(torch::Tensor hand_batches, torch::Tensor expectations, torch::jit::Module nn);
