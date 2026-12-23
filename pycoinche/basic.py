#!/usr/bin/env python3

'''Trains a ConviNet2 on random-play data (all 32 states of each round), once.'''
import math
from multiprocessing import cpu_count

import torch
from torch.utils.tensorboard import SummaryWriter
from torchinfo import summary

from .common import hmul, lmul, print_params
from .data import RESULT_SHAPE, STATES_SHAPE, gengames, suite_shuffle, tensors_to_loader
from .nets import ConviNet2 as CoincheNet
from .optim import dset_train


class PARAMS:

    # => Device related stuff
    DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
    DEVICE = torch.device(DEVICE)
    MINR = cpu_count()*16

    # => training params
    LOSS_FN = torch.nn.MSELoss()
    LR = 1e-3
    NEPOCHS = 10
    CLIPPING = 1

    # => data sizes
    HBYR = STATES_SHAPE[0] * 6
    BATCH_SIZE = 1024
    MINH = math.lcm(BATCH_SIZE, MINR*HBYR)
    # 64 kir => 12 Mih (+48Mih train) (*2, async) => 33.8 GiB
    HANDS = lmul(1024*HBYR, MINH)
    TRAIN_RATIO = .9


def main():
    print_params(PARAMS.__dict__)
    summary(CoincheNet(), input_size=(PARAMS.BATCH_SIZE,)+STATES_SHAPE[1:])

    rounds = PARAMS.HANDS * STATES_SHAPE[0]//PARAMS.HBYR
    states = torch.zeros((rounds,) + STATES_SHAPE, dtype=torch.int8)
    expect = torch.empty((rounds,) + RESULT_SHAPE, dtype=torch.uint8)
    gengames(states, expect)
    states, expect = states.flatten(end_dim=1), expect.flatten(end_dim=1)
    states, expect = suite_shuffle(states, expect)
    train_hands = hmul(states.shape[0]*PARAMS.TRAIN_RATIO, PARAMS.BATCH_SIZE)
    train_states = states[:train_hands].to(PARAMS.DEVICE)
    train_expect = expect[:train_hands].to(PARAMS.DEVICE)
    valid_states = states[train_hands:].to(PARAMS.DEVICE)
    valid_expect = expect[train_hands:].to(PARAMS.DEVICE)
    train_loader = tensors_to_loader(train_states,
                                     train_expect,
                                     PARAMS.BATCH_SIZE)
    valid_loader = tensors_to_loader(valid_states,
                                     valid_expect,
                                     PARAMS.BATCH_SIZE)
    model = CoincheNet().to(PARAMS.DEVICE)

    print("\ngo!\n")

    optimizer = torch.optim.Adam(model.parameters(), lr=PARAMS.LR)
    model = dset_train(train_loader, valid_loader, model,
                       max_epochs=PARAMS.NEPOCHS,
                       max_epoch_inc=PARAMS.NEPOCHS,
                       loss_fn=PARAMS.LOSS_FN,
                       optimizer=optimizer,
                       verbose=0,
                       clip=PARAMS.CLIPPING,
                       writer=SummaryWriter(),
                       )


if __name__ == '__main__':
    main()
