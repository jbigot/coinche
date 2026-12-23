'''The networks: each maps states [N][9][32] (see data) to predicted points [N][2].

A net must stay scriptable: the trainers hand scripted models to the C++ players.
multitrainer also constructs its net with a name, which only ConviNet2 and ConviNet accept so far.
'''
import math

import torch
from torch import nn
from torch import cuda

from . import data
from .data import arrange


INPUT_FEATURES = math.prod(data.game_shape[1:])
OUTPUT_FEATURES = math.prod(data.result_shape[1:])


class Tunable5Layer(nn.Module):
    '''A 5-hidden-layer perceptron whose widths, dropouts and activations are parameters,
    for the hyper-parameter search of tune.py'''

    def __init__(self, l1s, l1d, l1n, l2s, l2d, l2n, l3s, l3d, l3n, l4s, l4d, l4n, l5s, l5d, l5n,
                 **_):
        super(Tunable5Layer, self).__init__()
        NON_LINEARITIES = [nn.GELU, nn.RReLU, nn.Sigmoid]
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 2**l1s),
            nn.Dropout(p=l1d),
            NON_LINEARITIES[l1n](),
            nn.Linear(2**l1s, 2**l2s),
            nn.Dropout(p=l2d),
            NON_LINEARITIES[l2n](),
            nn.Linear(2**l2s, 2**l3s),
            nn.Dropout(p=l3d),
            NON_LINEARITIES[l3n](),
            nn.Linear(2**l3s, 2**l4s),
            nn.Dropout(p=l4d),
            NON_LINEARITIES[l4n](),
            nn.Linear(2**l4s, 2**l5s),
            nn.Dropout(p=l5d),
            NON_LINEARITIES[l5n](),
            nn.Linear(2**l5s, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class CamiNet(nn.Module):
    '''A perceptron with 4 hidden layers of 256, sigmoid activations'''

    def __init__(self):
        super(CamiNet, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 256),
            nn.Sigmoid(),
            nn.Linear(256, 256),
            nn.Sigmoid(),
            nn.Linear(256, 256),
            nn.Sigmoid(),
            nn.Linear(256, 256),
            nn.Sigmoid(),
            nn.Linear(256, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class ConviNet(nn.Module):
    '''Invariant to the order of the three non-trump suits, so needs no suit shuffling.

    A state is [9 card sets][4 suits][8 values], trump suit first. Each suit is seen as a
    whole column, its 8 values in all 9 card sets: the trump column goes through its own
    block; the three other columns go through one shared block, and their features are
    summed, an operation that ignores their order. Both results feed a common head.
    '''

    NB_SETS = data.game_shape[1]
    NB_SUITS = 4
    NB_VALUES = data.game_shape[2] // NB_SUITS
    COLUMN = NB_SETS * NB_VALUES

    @staticmethod
    def gen_suit_block(width):
        return nn.Sequential(
            nn.Linear(ConviNet.COLUMN, width),
            nn.GELU(),
            nn.Linear(width, width),
            nn.GELU(),
        )

    def __init__(self, name='', suit_width=128, head_width=128):
        super(ConviNet, self).__init__()
        self.name = name
        # copies TorchScript can see: it ignores class attributes
        self.nb_sets = ConviNet.NB_SETS
        self.nb_suits = ConviNet.NB_SUITS
        self.nb_values = ConviNet.NB_VALUES
        self.column = ConviNet.COLUMN
        self.trump = ConviNet.gen_suit_block(suit_width)
        self.plain = ConviNet.gen_suit_block(suit_width)
        self.head = nn.Sequential(
            nn.Linear(2*suit_width, head_width),
            nn.GELU(),
            nn.Linear(head_width, head_width),
            nn.GELU(),
            nn.Linear(head_width, OUTPUT_FEATURES),
        )

    def forward(self, x: torch.Tensor):
        # [N,9,32] -> [N,4,9*8]: one row per suit, holding that suit's column
        columns = x.reshape(-1, self.nb_sets, self.nb_suits, self.nb_values) \
            .transpose(1, 2).reshape(-1, self.nb_suits, self.column)
        trump = self.trump(columns[:, 0])
        plain = self.plain(columns[:, 1:]).sum(1)
        return self.head(torch.cat([trump, plain], 1))


class ConviNet2(nn.Module):
    '''Convolutions over the 8 values of each suit of each row, then over the 4 suits, then a
    perceptron, as 3D/2D/1D convolutions with dropout at every layer; depends on the order of the
    non-trump suits; the multitrainer default'''

    @staticmethod
    def gen_stack(np0, np1, np2, np3, np4, np5, np6):
        return nn.Sequential(
            # [N,9,4,8]
            nn.Unflatten(-3, (1, 9)),
            # [N,1,9,4,8]
            nn.Dropout(p=.2),
            nn.Conv3d(1, np0, (1, 1, 8)),
            # [N,np0,9,4,1]
            nn.Flatten(-2),
            # [N,np0,9,4]
            nn.Sigmoid(),
            nn.BatchNorm2d(np0),
            nn.Dropout(p=.18),
            nn.Conv2d(np0, np1, (1, 1)),
            # [N,np1,9,4]
            nn.Sigmoid(),
            nn.BatchNorm2d(np1),
            nn.Dropout(p=.16),
            nn.Conv2d(np1, np2, (1, 4)),
            # [N,np2,9,1]
            nn.Flatten(-2),
            # [N,np2,9]
            nn.Sigmoid(),
            nn.BatchNorm1d(np2),
            nn.Dropout(p=.14),
            nn.Conv1d(np2, np3, 1),
            # [N,np3,9]
            nn.GELU(),
            nn.BatchNorm1d(np3),
            nn.Dropout(p=.12),
            nn.Conv1d(np3, np3*np4, 9, groups=np3),
            # [N,np3*np4,1]
            nn.Flatten(),
            # [N,np3*np4]
            nn.GELU(),
            nn.Dropout(p=.1),
            nn.Linear(np3*np4, np5),
            # [N,np5]
            nn.GELU(),
            nn.Dropout(p=.08),
            nn.Linear(np5, np6),
            # [N,np6]
            nn.Sigmoid(),
            nn.Dropout(p=.06),
            nn.Linear(np6, OUTPUT_FEATURES),
            # [N,OUTPUT_FEATURES]
        )

    def __init__(self, name=''):
        super(ConviNet2, self).__init__()
        self.name = name
        self.stack = ConviNet2.gen_stack(32, 32, 64, 32, 8, 128, 128)

    def forward(self, x: torch.Tensor):
        return self.stack(x.view(-1, 9, 4, x.shape[-1]//4))
