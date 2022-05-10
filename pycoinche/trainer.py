#!/usr/bin/env python3

import itertools
import math
import statistics
import torch
from pycoinche.common import DroppingNN, Producer, eval_nn, gengames_nn, optim, test
from random import shuffle
from torch import nn
from torch.utils.data import DataLoader


# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
# => data sizes
TRAIN_SIZE = 2*1024*1024
TEST_SIZE = 1024
EVAL_SIZE = 1024
MB_SIZE = 1024
# => data prod
# keep WINDOW_SIZE = TRAIN_SIZE / (512 * threads * N), with N>3
WINDOW_SIZE = 32
# => training params
LOSS_FN = nn.L1Loss()
MAX_SUB_EPOCHS = 10
MAX_INC = 0
MAX_EPOCHS = 15
# => hyper_params
L1_SIZE = 128
L2_SIZE = 2048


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

    print(" ## Initial eval", end='', flush=True)
    model = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
    eval_mean, eval_std = eval_nn(EVAL_SIZE, model)
    hyper_epoch = 0
    print(f"\n ## Initial eval: {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})",
          flush=True)

    print("\n ## Initial optimization", end='', flush=True)
    with Producer(window=WINDOW_SIZE+4, prod_rounds=TRAIN_SIZE//(WINDOW_SIZE*32)) as producer:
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
    print(" ## post-optimization eval", end='', flush=True)
    eval_mean, eval_std = eval_nn(EVAL_SIZE, model)
    print(f"\n ## post-optimization eval: {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})",
          flush=True)

    model2 = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
    for hyper_epoch in range(100):
        print(f"\n ## Hyper epoch {hyper_epoch+1}", end='', flush=True)
        with Producer(
            window=WINDOW_SIZE+4,
            prod_rounds=2+TRAIN_SIZE//(WINDOW_SIZE*32),
            gen_func=lambda s, e:
                gengames_nn(s, e, torch.jit.script(model)._c, DEVICE)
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
            print(" ## post-epoch eval(1)...", end='', flush=True)
            eval_mean, eval_std = eval_nn(EVAL_SIZE, model)
            torch.save(model.state_dict(), f"model1-{hyper_epoch:0>2d}.pth")
            print(f"\n ## post-epoch eval(1): {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})",
                  flush=True)

            model2 = optim(producer,
                           model2,
                           train_size=TRAIN_SIZE,
                           mb_size=MB_SIZE,
                           max_epoch=MAX_EPOCHS,
                           max_sub_epoch=MAX_SUB_EPOCHS,
                           max_inc=MAX_INC,
                           test_size=TEST_SIZE,
                           loss_fn=LOSS_FN)
            print(" ## post-epoch eval(2)...", end='', flush=True)
            eval_mean2, eval_std2 = eval_nn(EVAL_SIZE, model2)
            torch.save(model2.state_dict(), f"model2-{hyper_epoch:0>2d}.pth")
            print(f"\n ## post-epoch eval(2): {eval_mean2*100:5.4g}% (±{eval_std2*100:4.3g})",
                  flush=True)

            if eval_mean2 > eval_mean:
                model = model2
                model2 = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
                print("\nReplacing model(1) by model(2)\n", flush=True)
            elif hyper_epoch % 10 == 9:
                model2 = DroppingNN(L1_SIZE, L2_SIZE).to(DEVICE)
                print("\nResetting model(2)\n", flush=True)


if __name__ == '__main__':
    main()
