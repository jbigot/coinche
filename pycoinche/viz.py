#!/usr/bin/env python3

'''Prints generated states with their labels, to inspect the encoding.'''
import os
import math
import numpy as np
from datetime import datetime
from functools import partial
from multiprocessing import cpu_count
from random import randrange

import torch

from .common import sviz
from .data import game_shape, gengames_nn, result_shape
from .nets import CamiNet

TRAIN_HANDS = 16 * game_shape[0]
PROD_ROUNDS = 16

assert TRAIN_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"


def gen_data(nb_hands, gen_func, prod_rounds=PROD_ROUNDS, subsamp=8):
    assert nb_hands % (prod_rounds*game_shape[0]) == 0, "Invalid size"
    pin_mem = True if torch.cuda.is_available() else False
    repeat = nb_hands//(prod_rounds*game_shape[0])
    ssh = (repeat, prod_rounds) + game_shape
    all_states = torch.zeros(ssh, dtype=torch.int8, pin_memory=pin_mem)
    esh = (repeat, prod_rounds) + result_shape
    all_expect = torch.empty(esh, dtype=torch.uint8, pin_memory=pin_mem)
    for id in range(repeat):
        gen_func(all_states[id], all_expect[id])
    all_states = all_states.view(ssh[0]*ssh[1], 4, ssh[2]//4, *ssh[3:])
    all_states = all_states[:, 0, -subsamp:]
    all_states = all_states.reshape(ssh[0]*ssh[1]*subsamp, *ssh[3:])
    all_expect = all_expect.view(esh[0]*esh[1], 4, esh[2]//4, *esh[3:])
    all_expect = all_expect[:, 0, -subsamp:]
    all_expect = all_expect.reshape(esh[0]*esh[1]*subsamp, *esh[3:])
    return all_states, all_expect


def main():
    print(f"TRAIN_HANDS = {TRAIN_HANDS}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")

    prod_model = CamiNet()
    gen_func = gengames_nn(prod_model, torch.device('cpu'))
    input, expect = gen_data(TRAIN_HANDS, gen_func, subsamp=1)
    for id in range(input.shape[0]):
        print()
        print()
        sviz(input[id])
        print(f"  => {expect[id]}")
        print()
        print()


if __name__ == '__main__':
    main()
