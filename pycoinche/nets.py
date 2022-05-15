import math

from torch import nn

from . import data


class DroppingNN(nn.Module):

    def __init__(self, l1s=2048, l2s=2048, *args, **kwargs):
        super(DroppingNN, self).__init__(*args, **kwargs)
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(math.prod(data.game_shape()[1:]), l1s),
            nn.ReLU(),
            nn.Dropout(p=.1),
            nn.Linear(l1s, l2s),
            nn.ReLU(),
            nn.Dropout(p=.1),
            nn.Linear(l2s, math.prod(data.result_shape()[1:])),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class CamiNN(nn.Module):

    def __init__(self, *args, **kwargs):
        super(DroppingNN, self).__init__(*args, **kwargs)
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(math.prod(data.game_shape()[1:]), 256),
            nn.ReLU(),
            nn.Linear(256, 256),
            nn.ReLU(),
            nn.Linear(256, 256),
            nn.ReLU(),
            nn.Linear(256, 256),
            nn.ReLU(),
            nn.Linear(256, math.prod(data.result_shape()[1:])),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class DeepNN(nn.Module):

    def __init__(self, *args, **kwargs):
        super(DeepNN, self).__init__(*args, **kwargs)
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(math.prod(data.game_shape()[1:]), 512),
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
            nn.Linear(2048, math.prod(data.result_shape()[1:])),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)
