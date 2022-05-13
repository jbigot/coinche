#!/usr/bin/env python3

import itertools
import math
import statistics
import torch
from pycoinche.common import DroppingNN, Producer, eval_nn, gengames_nn, full_train, test
from random import shuffle
from torch import nn
from torch.utils.data import DataLoader


# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
# => data sizes
TRAIN_SIZE = 256*1024
TEST_SIZE = 128*1024
EVAL_SIZE = 16*1024
MB_SIZE = 512
# => data prod
# keep WINDOW_SIZE = TRAIN_SIZE / (512 * threads * N), with N>3
WINDOW_SIZE = 4
# => training params
LOSS_FN = nn.L1Loss()
MAX_EPOCHS = 5
MAX_EPOCH_INC = 0
MAX_DSETS = 50
MAX_DSET_INC = 6
# => hyper_params
L1_SIZE = 256
L2_SIZE = 2048


def train_and_print(producer, model, hyper_epoch, id):
    print(f" ### Training(#{id})\n", flush=True)
    model = full_train(producer,
                       model,
                       loss_fn=LOSS_FN,
                       train_size=TRAIN_SIZE,
                       test_size=TEST_SIZE,
                       mb_size=MB_SIZE,
                       max_dsets=MAX_DSETS,
                       max_dset_inc=MAX_DSET_INC,
                       max_epochs=MAX_EPOCHS,
                       max_epoch_inc=MAX_EPOCH_INC,
                       save=f"model-{hyper_epoch:0>2d}",
                       )
    print(f" ### Eval(#{id})", end='', flush=True)
    eval_mean, eval_std = eval_nn(EVAL_SIZE, model, DEVICE)
    print(f"\n ### Eval(#{id}): {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})",
          flush=True)
    return model, eval_mean


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"WINDOW_SIZE = {WINDOW_SIZE}")
    print(f"TRAIN_SIZE = {TRAIN_SIZE}")
    print(f"TEST_SIZE = {TEST_SIZE}")
    print(f"EVAL_SIZE = {EVAL_SIZE}")
    print(f"MB_SIZE = {MB_SIZE}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"MAX_EPOCH_INC = {MAX_EPOCH_INC}")
    print(f"MAX_DSETS = {MAX_DSETS}")
    print(f"MAX_DSET_INC = {MAX_DSET_INC}")
    print(f"L1_SIZE = {L1_SIZE}")
    print(f"L2_SIZE = {L2_SIZE}")

    model = DroppingNN(L1_SIZE, L2_SIZE)
    model.to(DEVICE)
    new_model = DroppingNN(L1_SIZE, L2_SIZE)
    for hyper_epoch in range(100):
        print(f"\n\n # Hyper epoch {hyper_epoch+1}", end='', flush=True)
        with Producer(
            window=WINDOW_SIZE+4,
            prod_rounds=TRAIN_SIZE//(WINDOW_SIZE*16),
            gen_func=gengames_nn(model, DEVICE)
        ) as producer:
            print("...\n", flush=True)
            model, eval = train_and_print(producer,
                                          model,
                                          hyper_epoch,
                                          1)

            if hyper_epoch % 3 == 2:
                print()
                new_model = DroppingNN(L1_SIZE, L2_SIZE)
                new_model.to(DEVICE)
                new_model, new_eval = train_and_print(producer,
                                                      new_model,
                                                      hyper_epoch,
                                                      2)
                if new_eval > eval:
                    model = new_model
                    new_model = DroppingNN(L1_SIZE, L2_SIZE)
                    print("\n ## model(1) <= model(2)\n", flush=True)

        torch.save(model.state_dict(), f"model-{hyper_epoch:0>2d}.pth")


if __name__ == '__main__':
    main()
