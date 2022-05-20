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


class Tunable5Layer(nn.Module):

    def __init__(self, l1s, l1d, l1n, l2s, l2d, l2n, l3s, l3d, l3n, l4s, l4d, l4n, l5s, l5d, l5n, **_):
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


CamiNN = CamiNet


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
            nn.Linear(INPUT_FEATURES, 256),
            nn.Dropout(p=.3),
            nn.Sigmoid(),
            nn.Linear(256, 64),
            nn.Dropout(p=.2),
            nn.Sigmoid(),
            nn.Linear(64, 64),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(64, 64),
            nn.Dropout(p=.09),
            nn.Sigmoid(),
            nn.Linear(64, 64),
            nn.Dropout(p=.08),
            nn.Sigmoid(),
            nn.Linear(64, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)
