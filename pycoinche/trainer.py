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
TRAIN_SIZE = 2*1024*1024
TEST_SIZE = 4*1024
EVAL_SIZE = 4*1024
MB_SIZE = 1024
# => data prod
# keep WINDOW_SIZE = TRAIN_SIZE / (512 * threads * N), with N>3
WINDOW_SIZE = 32
# => training params
LOSS_FN = nn.L1Loss()
MAX_EPOCHS = 10
MAX_EPOCH_INC = 1
MAX_DSETS = 50
MAX_DSET_INC = 5
# => hyper_params
L1_SIZE = 256
L2_SIZE = 2048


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
    print(flush=True)

    model1 = DroppingNN(L1_SIZE, L2_SIZE)
    model2 = DroppingNN(L1_SIZE, L2_SIZE)
    for hyper_epoch in range(100):
        print(f"\n # Hyper epoch {hyper_epoch+1}", end='', flush=True)
        with Producer(
            window=WINDOW_SIZE+4,
            prod_rounds=2+TRAIN_SIZE//(WINDOW_SIZE*16),
            gen_func=lambda s, e:
                gengames_nn(s, e, torch.jit.script(model1)._c, DEVICE)
        ) as producer:
            print("...\n\n", flush=True)

            model1 = full_train(producer,
                                model1,
                                loss_fn=LOSS_FN,
                                train_size=TRAIN_SIZE,
                                test_size=TEST_SIZE,
                                mb_size=MB_SIZE,
                                max_dsets=MAX_DSETS,
                                max_dset_inc=MAX_DSET_INC,
                                max_epochs=MAX_EPOCHS,
                                max_epoch_inc=MAX_EPOCH_INC,
                                )
            print(" ### post-epoch eval(1)", end='', flush=True)
            eval_mean1, eval_std1 = eval_nn(EVAL_SIZE, model1, DEVICE)
            torch.save(model1.state_dict(), f"model1-{hyper_epoch:0>2d}.pth")
            print(f"\n ### post-epoch eval(1): {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})",
                  flush=True)

            model2 = full_train(producer,
                                model2,
                                loss_fn=LOSS_FN,
                                train_size=TRAIN_SIZE,
                                test_size=TEST_SIZE,
                                mb_size=MB_SIZE,
                                max_dsets=MAX_DSETS,
                                max_dset_inc=MAX_DSET_INC,
                                max_epochs=MAX_EPOCHS,
                                max_epoch_inc=MAX_EPOCH_INC,
                                )
            print(" ### post-epoch eval(2)", end='', flush=True)
            eval_mean2, eval_std2 = eval_nn(EVAL_SIZE, model2, DEVICE)
            torch.save(model2.state_dict(), f"model2-{hyper_epoch:0>2d}.pth")
            print(f"\n ### post-epoch eval(2): {eval_mean2*100:5.4g}% (±{eval_std2*100:4.3g})",
                  flush=True)

            if eval_mean2 > eval_mean1:
                model1 = model2
                model2 = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
                print("\n ### Replacing model(1) by model(2)\n", flush=True)
            elif hyper_epoch % 10 == 9:
                model2 = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
                print("\n ### Resetting model(2)\n", flush=True)


if __name__ == '__main__':
    main()
