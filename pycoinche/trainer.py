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
TRAIN_SIZE = 4*1024*1024
# keep TRAIN_GEN_SLICES = TRAIN_SIZE / (512 * threads * N), with N>3
TRAIN_GEN_SLICES = 4
TEST_SIZE = 128*1024
EVAL_SIZE = 16*1024
MB_SIZE = 512
# => training params
LOSS_FN = nn.L1Loss()
MAX_EPOCHS = 5
MAX_EPOCH_INC = 0
MAX_DSETS = 50
MAX_DSET_INC = 6
# => hyper_params
L1_SIZE = 256
L2_SIZE = 2048


def do_train(producer, model, id):
    print(f" ## Training(#{id})", flush=True)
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
                       save=f"model{id}",
                       )
    print()
    return model


def do_eval(model, id):
    print(f" ## Eval(#{id})", end='', flush=True)
    eval_mean, eval_std = eval_nn(EVAL_SIZE, model, DEVICE)
    print(f"\n    Eval(#{id}): {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})",
          flush=True)
    print()
    return eval_mean


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"TRAIN_SIZE = {TRAIN_SIZE}")
    print(f"TRAIN_GEN_SLICES = {TRAIN_GEN_SLICES}")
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
    new_model = None
    for hepoch in range(100):
        print(f"\n\n # Hyper epoch {hepoch+1}", end='', flush=True)
        with Producer(
            window=TRAIN_GEN_SLICES+2,
            prod_rounds=TRAIN_SIZE//(TRAIN_GEN_SLICES*32),
            gen_func=gengames_nn(model, torch.device("cpu"))
        ) as producer:
            print("...\n", flush=True)
            model = do_train(producer, model, f"{hepoch:0>2d}")

            if hepoch % 3 == 2:
                print()
                new_model = DroppingNN(L1_SIZE, L2_SIZE)
                new_model.to(DEVICE)
                new_model = do_train(producer, new_model, f"bis-{hepoch:0>2d}")

        eval = do_eval(model, f"{hepoch:0>2d}")
        if new_model is not None:
            new_eval = do_eval(new_model, f"bis-{hepoch:0>2d}")
            if new_eval > eval:
                model = new_model
                new_model = None
                print("\n ## Update model = modelbis\n", flush=True)

        torch.save(model.state_dict(), f"model-{hepoch:0>2d}.pth")


if __name__ == '__main__':
    main()
