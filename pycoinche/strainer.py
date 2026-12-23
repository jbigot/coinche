#!/usr/bin/env python3

'''Trains on self-play data of a stored model (PROD_PARAMS), with explicit training parameters.'''
import os
import math
from functools import partial
from multiprocessing import cpu_count

import torch
import torch.nn as nn
from torch import Tensor
from torch.utils.data import ConcatDataset, DataLoader, TensorDataset

from .data import Producer, game_shape, gengames_nn, result_shape
from .nets import CamiNet, Tunable5Layer
from .optim import epoch_train, eval_nn, test_loss
from .common import ufmt

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
PROD_PARAMS = '/gpfs/users/bigotj/coinche/wk/2022-05-15_16-26-1722798/model-025.pth'
# => data sizes
TRAIN_HANDS = 256*1024  # 4Mih => 1.1GiB
VALID_HANDS = TRAIN_HANDS//4  # 1Mih  => 288MiB
NB_SUBEVAL = 32
EVAL_ROUNDS = VALID_HANDS//(game_shape[0]*NB_SUBEVAL)
# => training params
LOSS_FN = torch.nn.MSELoss()
MAX_EPOCHS = 2
BATCH_SIZE = 64
TRAIN_PARAMS = {
    'l1d': 0.0018665,
    'l1n': 2,
    'l1s': 8,
    'l2d': 0.00294018,
    'l2n': 1,
    'l2s': 8,
    'l3d': 0.343028,
    'l3n': 0,
    'l3s': 7,
    'l4d': 0.778245,
    'l4n': 2,
    'l4s': 11,
    'l5d': 0.00222957,
    'l5n': 0,
    'l5s': 3,
}

# 32kir => 1Mih => 288MiB
PROD_ROUNDS = min(32*1024, VALID_HANDS//game_shape[0])

assert TRAIN_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"
assert VALID_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"


def dset_train(trainset, validset):

    net = Tunable5Layer(**TRAIN_PARAMS).to(DEVICE)

    optimizer = torch.optim.SGD(net.parameters(),
                                lr=0.00042608,
                                momentum=0.135804)

    nbatch = trainset[0].shape[0]//BATCH_SIZE
    trainloader = list(zip(
        torch.chunk(trainset[0].to(DEVICE, non_blocking=True), nbatch),
        torch.chunk(trainset[1].to(DEVICE, non_blocking=True), nbatch)
    ))

    nbatch = validset[0].shape[0]//BATCH_SIZE
    validloader = list(zip(
        torch.chunk(validset[0].to(DEVICE, non_blocking=True), nbatch),
        torch.chunk(validset[1].to(DEVICE, non_blocking=True), nbatch)
    ))

    for epoch in range(MAX_EPOCHS):
        net = epoch_train(trainloader, net,
                          loss_fn=LOSS_FN,
                          optimizer=optimizer,
                          verbose=2,
                          )
        loss = test_loss(validloader, net, loss_fn=LOSS_FN)
        # win_ratio, win_stddev = eval_nn(EVAL_ROUNDS, net,
        # device=PROD_DEVICE,
        # nb_subeval=NB_SUBEVAL,
        # verbose=0)
        print(f" ***** epoch {epoch}, loss={loss}, "
              # f"win_ratio={win_ratio*100:.3g}% "
              # f"(±{win_stddev*100:.2g}) *****")
              " *****")
    return net


def gen_data(nb_hands, gen_func, prod_rounds=PROD_ROUNDS):
    assert nb_hands % (prod_rounds*game_shape[0]) == 0, "Invalid size"
    pin_mem = True if torch.cuda.is_available() else False
    repeat = nb_hands//(prod_rounds*game_shape[0])
    ssh = (repeat, prod_rounds) + game_shape
    all_states = torch.empty(ssh, dtype=torch.int8, pin_memory=pin_mem)
    esh = (repeat, prod_rounds) + result_shape
    all_expect = torch.empty(esh, dtype=torch.uint8, pin_memory=pin_mem)
    # for id in range(repeat):
    # gen_func(all_states[id], all_expect[id])
    # print(f"({ufmt(prod_rounds*(id+1)*ssh[1]*ssh[2])}h/{ufmt(nb_hands)}h) ",
    # end='', flush=True)
    all_states = all_states.view(ssh[0]*ssh[1]*ssh[2], *ssh[3:])
    all_expect = all_expect.view(esh[0]*esh[1]*esh[2], *esh[3:])
    print(flush=True)
    return all_states, all_expect


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"PROD_PARAMS = {PROD_PARAMS}")
    print(f"TRAIN_HANDS = {TRAIN_HANDS}")
    print(f"VALID_HANDS = {VALID_HANDS}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"EVAL_ROUNDS = {EVAL_ROUNDS}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"BATCH_SIZE = {BATCH_SIZE}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")

    prod_model = CamiNet()
    if os.path.exists(PROD_PARAMS):
        prod_model.load_state_dict(torch.load(PROD_PARAMS))
    gen_func = gengames_nn(prod_model, PROD_DEVICE)

    print("Gen trainset ", end='', flush=True)
    trainset = gen_data(TRAIN_HANDS, gen_func)

    print("Gen validset ", end='', flush=True)
    validset = gen_data(VALID_HANDS, gen_func)

    model = dset_train(trainset=trainset, validset=validset)

    # win_ratio, win_stddev = eval_nn(EVAL_ROUNDS, model,
    # device=DEVICE, nb_subeval=NB_SUBEVAL)
    # print(f"Final win ratio: {win_ratio*100:.3g} (±{win_stddev*100:.2g})")


if __name__ == '__main__':
    main()
