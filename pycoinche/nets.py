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


cuda_is_available = torch.cuda.is_available()


class ConviNet(nn.Module):

    @staticmethod
    def convl(pc, sc, hc, outc):
        # [N,pc,sc,hc]
        return [nn.Conv2d(pc, pc*outc, (1, hc), groups=pc),
                # [N,pc*outc,sc,1]
                nn.Sigmoid(),
                nn.Flatten(-2), ]
        # [N,pc*outc,sc]

    @staticmethod
    def tstack(pc, np):
        return nn.Sequential(
            # [N,pc,8]
            nn.Conv1d(pc, pc*np, 8, groups=pc),
            # [N,pc*np,1]
            nn.Sigmoid(),
            nn.Flatten(-2),
            # [N,pc*np]
            nn.Unflatten(-1, (pc, np)),
            # [N,pc,np]
            nn.Conv1d(pc, pc*np, np, groups=pc),
            # [N,pc*np,1]
            nn.Sigmoid(),
            nn.Flatten(-2),
            # [N,pc*np]
        )

    @staticmethod
    def nstack(pc, np):
        return nn.Sequential(
            # [N,pc,3,8]
            nn.Conv2d(pc, pc*np, (1, 8), groups=pc),
            # [N,pc*np,3,1]
            nn.Sigmoid(),
            nn.Flatten(-2),
            # [N,pc*np,3]
            nn.Unflatten(-2, (pc, np)),
            # [N,pc,np,3]
            nn.Conv2d(pc, pc*np, (np, 1), groups=pc),
            # [N,pc*np,1,3]
            nn.Sigmoid(),
            nn.Flatten(-2),
            # [N,pc*np,3]
            nn.MaxPool1d(3),
            # [N,pc*np,1]
            nn.Flatten(-2),
            # [N,pc*np]
        )

    def __init__(self, name=''):
        super(ConviNet, self).__init__()
        self.name = name
        self.htstack = ConviNet.tstack(4, 128)
        self.hnstack = ConviNet.nstack(4, 128)
        self.ttstack = ConviNet.tstack(3, 128)
        self.tnstack = ConviNet.nstack(3, 128)
        self.ctstack = ConviNet.tstack(2, 128)
        self.cnstack = ConviNet.nstack(2, 128)
        self.fstack = nn.Sequential(
            # [N,2304]
            nn.Flatten(),
            nn.Linear(2304, 128),
            nn.GELU(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, OUTPUT_FEATURES),
            nn.Flatten(),
        )
        if cuda_is_available:
            self.streams = [s() for s in [cuda.Stream]*6]
            self.forward = self.forward_cuda
        else:
            self.streams = [None]*6
            self.forward = self.forward_cpu

    def forward_cuda(self, x: torch.Tensor):
        x = x.view(-1, 9, 4, x.shape[-1]//4)
        with cuda.stream(self.streams[0]):
            ht = self.htstack(x[..., 0:4, 0, :])
        with cuda.stream(self.streams[1]):
            hn = self.hnstack(x[..., 0:4, 1:, :])
        with cuda.stream(self.streams[2]):
            tt = self.ttstack(x[..., 4:7, 0, :])
        with cuda.stream(self.streams[3]):
            tn = self.tnstack(x[..., 4:7, 1:, :])
        with cuda.stream(self.streams[4]):
            ct = self.ctstack(x[..., 7:, 0, :])
        with cuda.stream(self.streams[5]):
            cn = self.cnstack(x[..., 7:, 1:, :])
        for s in self.streams:
            cuda.current_stream().wait_stream(s)
        return self.fstack(torch.cat([ht, hn, tt, tn, ct, cn, ], 1))

    def forward_cpu(self, x: torch.Tensor):
        x = x.view(-1, 9, 4, x.shape[-1]//4)
        ht = self.htstack(x[..., 0:4, 0, :])
        hn = self.hnstack(x[..., 0:4, 1:, :])
        tt = self.ttstack(x[..., 4:7, 0, :])
        tn = self.tnstack(x[..., 4:7, 1:, :])
        ct = self.ctstack(x[..., 7:, 0, :])
        cn = self.cnstack(x[..., 7:, 1:, :])
        return self.fstack(torch.cat([ht, hn, tt, tn, ct, cn, ], 1))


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
