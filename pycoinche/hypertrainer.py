#!/usr/bin/env python3

'''Grid search over the layer sizes of a perceptron trained on random-play data.

Stale: it imports nets.DroppingNN and optim.test, which no longer exist.
'''
import itertools
import math
import statistics
import torch

from random import shuffle
from torch import nn
from torch.utils.data import DataLoader

from .data import Producer
from .optim import full_train, test
from .nets import DroppingNN


# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
# => data prod
WINDOW_SIZE = 16
# => data sizes
TRAINING_SIZE = 1024*1024
TEST_SIZE = 64*1024
MB_SIZE = 1024
# => training params
MAX_EPOCHS = 100
MAX_INC = 25
BEST_OF = 3
# => hyper_params
L1_SIZES = [128, 256]
L2_SIZES = [2048, 4092, 8192]


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"WINDOW_SIZE = {WINDOW_SIZE}")
    print(f"TRAINING_SIZE = {TRAINING_SIZE}")
    print(f"TEST_SIZE = {TEST_SIZE}")
    print(f"MB_SIZE = {MB_SIZE}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"MAX_INC = {MAX_INC}")
    print(f"BEST_OF = {BEST_OF}")
    print(f"L1_SIZES = {L1_SIZES}")
    print(f"L2_SIZES = {L2_SIZES}")

    # data
    print("Loading test data...", flush=True)
    with Producer(window=WINDOW_SIZE, prod_rounds=2*TRAIN_SIZE//WINDOW_SIZE) as datagen:
        test_loader = DataLoader(datagen(TEST_SIZE),
                                 MB_SIZE, drop_last=True)

        # Hyper-optimization loop
        best_loss = math.inf
        best_params = ""
        all_losses = torch.full((len(L1_SIZES), len(L2_SIZES)), math.inf)
        hyper_params = list(itertools.product(
            enumerate(L1_SIZES), enumerate(L2_SIZES)))
        shuffle(hyper_params)
        for (l1s_id, l1s), (l2s_id, l2s) in hyper_params:
            loss = []
            for retry in range(BEST_OF):
                print(f"DroppingNN({l1s}, {l2s}): try {retry+1}/{BEST_OF}",
                      flush=True)
                model = full_train(datagen,
                                   DroppingNN(l1s, l2s),
                                   train_size=TRAINING_SIZE,
                                   mb_size=MB_SIZE,
                                   max_epoch=MAX_EPOCHS,
                                   max_inc=MAX_INC,
                                   test_size=TEST_SIZE)
                loss.append(test(nn.MSELoss(), model, test_loader))
                print(f"DroppingNN({l1s}, {l2s}): try {retry+1}/{BEST_OF}"
                      f" => {loss}", flush=True)
            loss = statistics.median(loss)
            all_losses[l1s_id, l2s_id] = loss
            if loss < best_loss:
                best_loss = loss
                best_params = f"DroppingNN({l1s}, {l2s})"
            print(f"DroppingNN({l1s}, {l2s}) => {loss}")
            print(f"Losses: {all_losses}")
            print(
                f"Current best    {best_params}: {best_loss:.5g}", flush=True)
            torch.save(all_losses, 'losses.pt')

        print(f"Finished, {best_params}: {best_loss:.5g}", flush=True)


if __name__ == '__main__':
    main()
