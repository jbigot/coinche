#!/usr/bin/env python3

import itertools
import math
import statistics
import torch
from pycoinche.common import DroppingNN, Producer, optim, test, eval_nn
from random import shuffle
from torch import nn
from torch.utils.data import DataLoader
from ._cxx import gengames_nn


# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
# => data prod
WINDOW_SIZE = 1024
# => data sizes
TRAIN_SIZE = 1024*1024
TEST_SIZE = 128*1024
EVAL_SIZE = 1024
MB_SIZE = 4096
# => training params
LOSS_FN = nn.L1Loss()
MAX_SUB_EPOCHS = 3
MAX_INC = 5
MAX_EPOCHS = 10
# => hyper_params
L1_SIZE = 512
L2_SIZE = 8192


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"WINDOW_SIZE = {WINDOW_SIZE}")
    print(f"TRAIN_SIZE = {TRAIN_SIZE}")
    print(f"TEST_SIZE = {TEST_SIZE}")
    print(f"EVAL_SIZE = {EVAL_SIZE}")
    print(f"MB_SIZE = {MB_SIZE}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"MAX_SUB_EPOCHS = {MAX_SUB_EPOCHS}")
    print(f"MAX_INC = {MAX_INC}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"L1_SIZE = {L1_SIZE}")
    print(f"L2_SIZE = {L2_SIZE}")
    print(flush=True)

    print(" ## Initial eval...", flush=True)
    model = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
    eval = eval_nn(EVAL_SIZE, torch.jit.script(model)._c, DEVICE)*100
    print(f" ## Initial eval: {eval:5.4g}%", flush=True)

    print(" ## Initial optimization...", flush=True)
    with Producer(window=WINDOW_SIZE, prod_rounds=2+TRAIN_SIZE//(WINDOW_SIZE*32)) as producer:
        model = optim(producer,
                      model,
                      train_size=TRAIN_SIZE,
                      mb_size=MB_SIZE,
                      max_epoch=MAX_EPOCHS,
                      max_sub_epoch=MAX_SUB_EPOCHS,
                      max_inc=MAX_INC,
                      test_size=TEST_SIZE,
                      loss_fn=LOSS_FN)
    print(" ## post-optimization eval", end='', flush=True)
    eval = torch.empty((10))
    for evid in range(10):
        eval[evid] = eval_nn(EVAL_SIZE, torch.jit.script(model)._c, DEVICE)*100
        print(".", end='', flush=True)
    eval_mean = torch.mean(eval)
    eval_std = torch.std(eval)
    print(f"\n ## post-optimization eval: {eval_mean:5.4g}% (±{eval_std:4.3g})",
          flush=True)

    for hyper_epoch in range(100):
        print(f"\n ## Hyper epoch {hyper_epoch+1}", end='', flush=True)
        with Producer(
            window=WINDOW_SIZE,
            prod_rounds=2+TRAIN_SIZE//(WINDOW_SIZE*32),
            gen_func=lambda s, e: gengames_nn(
                s, e, torch.jit.script(model)._c, DEVICE)
        ) as producer:
            print("...", flush=True)
            model = optim(producer,
                          model,
                          train_size=TRAIN_SIZE,
                          mb_size=MB_SIZE,
                          max_epoch=MAX_EPOCHS,
                          max_sub_epoch=MAX_SUB_EPOCHS,
                          max_inc=MAX_INC,
                          test_size=TEST_SIZE,
                          loss_fn=LOSS_FN)
            print(" ## post-epoch eval...", end='', flush=True)
            eval = torch.empty((10))
            for evid in range(10):
                eval[evid] = eval_nn(
                    EVAL_SIZE, torch.jit.script(model)._c, DEVICE)*100
                print(".", end='', flush=True)
            eval_mean = torch.mean(eval)
            eval_std = torch.std(eval)
            print(f"\n ## post-epoch eval: {eval_mean:5.4g}% (±{eval_std:4.3g})",
                  flush=True)


if __name__ == '__main__':
    main()
