import math

import torch
from torch import nn
from torch import cuda

from . import data
from .data import arrange


INPUT_FEATURES = math.prod(data.game_shape[1:])
OUTPUT_FEATURES = math.prod(data.result_shape[1:])


class Tunable5Layer(nn.Module):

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

    @staticmethod
    def convl(pc, inc, outc, *, dup=False, flat=False):
        first = [
            # [N,pc,inc,6]
            nn.Conv2d(pc, pc*outc, (inc, 1), groups=pc),
            # [N,pc*outc,1,6]
        ] if dup else [
            # [N,pc,inc]
            nn.Conv1d(pc, pc*outc, inc, groups=pc),
            # [N,pc*outc,1]
        ]
        last = [] if flat else [
            # [N,pc*outc,6?]
            nn.Unflatten(1, (pc, outc)),
            # [N,pc,outc,6?]
        ]
        return first + [
            # [N,pc*outc,1,6?]
            nn.Sigmoid(),
            nn.Flatten(-2),
            # [N,pc*outc,6?]
        ] + last

    @staticmethod
    def tstack(pc, np):
        return nn.Sequential(
            # [N,pc,8]
            *ConviNet.convl(pc, 8, np*pc),
            # [N,pc,pc*np]
            *ConviNet.convl(pc, np*pc, np, flat=True),
            # [N,pc*np]
        )

    @staticmethod
    def nstack(pc, np):
        return nn.Sequential(
            # [N,pc,24,6]
            *ConviNet.convl(pc, 24, np*pc, dup=True),
            # [N,pc,np*pc,6]
            *ConviNet.convl(pc, np*pc, np, dup=True, flat=True),
            # [N,np*pc,6]
            nn.MaxPool1d(6),
            # [N,np*pc,1]
            nn.Flatten(-2),
            # [N,np*pc]
        )

    def __init__(self):
        super(ConviNet, self).__init__()
        self.htstack = ConviNet.tstack(4, 64)
        self.hnstack = ConviNet.nstack(4, 192)
        self.ttstack = ConviNet.tstack(3, 64)
        self.tnstack = ConviNet.nstack(3, 192)
        self.ctstack = ConviNet.tstack(2, 64)
        self.cnstack = ConviNet.nstack(2, 192)
        self.fstack = nn.Sequential(
            # [N,2304]
            nn.Flatten(),
            nn.Linear(2304, 2304),
            nn.GELU(),
            nn.Linear(2304, 128),
            nn.GELU(),
            nn.Linear(128, 128),
            nn.Sigmoid(),
            nn.Linear(128, OUTPUT_FEATURES),
            nn.Flatten(),
        )

    def forward(self, x: torch.Tensor):
        x = x.view(*x.shape[:-1], 4, x.shape[-1]//4)
        h = x[..., 0:4, :, :]  # [N,4,4,8]
        ht = h[..., 0, :]  # [N,4,8]
        hn = arrange(h[..., 1:, :]).view(-1, 4, 6, 24)  # [N,4,6,24]
        hn = hn.permute(0, 1, 3, 2)  # [N,4,24,6]
        t = x[..., 4:7, :, :]  # [N,3,4,8]
        tt = t[..., 0, :]  # [N,3,8]
        tn = arrange(t[..., 1:, :]).view(-1, 3, 6, 24)  # [N,3,6,24]
        tn = tn.permute(0, 1, 3, 2)  # [N,3,24,6]
        c = x[..., 7:, :, :]  # [N,2,4,8]
        ct = c[..., 0, :]  # [N,2,8]
        cn = arrange(c[..., 1:, :]).view(-1, 2, 6, 24)  # [N,2,6,24]
        cn = cn.permute(0, 1, 3, 2)  # [N,2,24,6]
        if False: #torch.cuda.is_available():
            streams = [s() for s in [cuda.Stream]*6]
            main_stream = cuda.current_stream()

            def dep_stream():
                main_stream.wait_stream(cuda.current_stream())
        else:
            streams = [None]*6
            def dep_stream(): pass
        with cuda.stream(streams[0]):
            ht = self.htstack(ht)
            dep_stream()
        with cuda.stream(streams[1]):
            hn = self.hnstack(hn)
            dep_stream()
        with cuda.stream(streams[2]):
            tt = self.ttstack(tt)
            dep_stream()
        with cuda.stream(streams[3]):
            tn = self.tnstack(tn)
            dep_stream()
        with cuda.stream(streams[4]):
            ct = self.ctstack(ct)
            dep_stream()
        with cuda.stream(streams[5]):
            cn = self.cnstack(cn)
            dep_stream()
        return self.fstack(torch.cat([ht, hn, tt, tn, ct, cn, ], 1))
