import math

from torch import nn

from . import data


INPUT_FEATURES = math.prod(data.game_shape[1:])
OUTPUT_FEATURES = math.prod(data.result_shape[1:])


class DroppingNN(nn.Module):

    def __init__(self, l1s=2048, l2s=2048):
        super(DroppingNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, l1s),
            nn.ReLU(),
            nn.Dropout(p=.1),
            nn.Linear(l1s, l2s),
            nn.ReLU(),
            nn.Dropout(p=.1),
            nn.Linear(l2s, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class CamiNN(nn.Module):

    def __init__(self):
        super(CamiNN, self).__init__()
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


class DeepNN(nn.Module):

    def __init__(self):
        super(DeepNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 512),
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

    def forward(self, x):
        return self.stack(x)


class SkinNN(nn.Module):

    def __init__(self):
        super(SkinNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 512),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(512, 256),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(256, 128),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(128, 64),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(64, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class SkinnyNN(nn.Module):

    def __init__(self):
        super(SkinnyNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 512),
            nn.LeakyReLU(),
            nn.Linear(512, 512),
            nn.LeakyReLU(),
            nn.Linear(512, 128),
            nn.LeakyReLU(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class SkinnyNN2(nn.Module):

    def __init__(self):
        super(SkinnyNN2, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 512),
            nn.LeakyReLU(),
            nn.Linear(512, 512),
            nn.LeakyReLU(),
            nn.Linear(512, 128),
            nn.LeakyReLU(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, OUTPUT_FEATURES),
            nn.Sigmoid(),
            nn.Linear(OUTPUT_FEATURES, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class SkinnyNN3(nn.Module):

    def __init__(self):
        super(SkinnyNN2, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(INPUT_FEATURES, 512),
            nn.Sigmoid(),
            nn.Linear(512, 512),
            nn.Sigmoid(),
            nn.Linear(512, 128),
            nn.Sigmoid(),
            nn.Linear(128, 128),
            nn.LeakyReLU(),
            nn.Linear(128, 128),
            nn.LeakyReLU(),
            nn.Linear(128, OUTPUT_FEATURES),
            nn.Sigmoid(),
            nn.Linear(OUTPUT_FEATURES, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)
