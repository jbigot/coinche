import math

import torch
from torch import nn

from . import data


INPUT_FEATURES = math.prod(data.game_shape[1:])
OUTPUT_FEATURES = math.prod(data.result_shape[1:])


class Tunable5Layer(nn.Module):

    def __init__(self, l1s, l1d, l1n, l2s, l2d, l2n, l3s, l3d, l3n, l4s, l4d, l4n, l5s, l5d, l5n,
                 **_):
        super(Tunable5Layer, self).__init__()
        NON_LINEARITIES = [nn.GELU, nn.LeakyReLU, nn.PReLU,
                           nn.RReLU, nn.Sigmoid, nn.Tanh]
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

    def __init__(self):
        super(ConviNet, self).__init__()
        # input: [9,32]
        self.stack = nn.Sequential(
            nn.Unflatten(1, (4, 8)),
            # [9,4,8]
            nn.Conv1d(),
            nn.Linear(INPUT_FEATURES, 512),
            nn.Flatten(),
            nn.Sigmoid(),
            nn.Linear(512, 512),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(512, 512),
            nn.Dropout(p=.08),
            nn.Sigmoid(),
            nn.Linear(512, 2048),
            nn.Dropout(p=.02),
            nn.Sigmoid(),
            nn.Linear(2048, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x: torch.Tensor):
        x = x.view(data.game_shape[1], 4, data.game_shape[2]//4)
        hands = x[0:4]
        hands_trump = hands[:, 0:1]
        hands_norm = hands[:, 1:]
        tricks = x[4:7]
        gains = x[7:9]
        return self.stack(x)
