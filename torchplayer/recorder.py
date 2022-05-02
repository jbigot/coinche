#!/usr/bin/env python3

import torch

from datetime import datetime
from torch import Tensor
from pycoinche import gengames

NB_CARDS = 32
NB_CARDSETS = 9
NB_TEAMS = 2
NB_TR_RNDS = 300000
NB_TST_RNDS = 10000
NB_ROUNDS = NB_TR_RNDS + NB_TST_RNDS
TOTSIZE = NB_ROUNDS * NB_CARDS * NB_CARDSETS * NB_CARDS * 8


def ufmt(num, binary=True):
    THSD = 1024.0 if binary else 1000.0
    YOTTA = "Yi" if binary else "Y"
    if binary:
        UNITS = ["", "ki", "Mi", "Gi", "Ti", "Pi", "Ei", "Zi"]
    else:
        UNITS = ["", "k", "M", "G", "T", "P", "E", "Z"]

    for unit in UNITS:
        if abs(num) < THSD:
            return f"{num:.3g}{unit}"
        num /= THSD
    return f"{num:.3g}{YOTTA}"


def save(data, file):
    outmod = torch.nn.Module()
    if isinstance(data, dict):
        outmod._parameters |= data
    else:
        try:
            for ii, vv in enumerate(data):
                outmod._parameters[str(ii)] = vv
        except BaseException:
            outmod._parameters['0'] = data
    outmod = torch.jit.script(outmod)
    torch.jit.save(outmod, file)


def main():
    print(f"Starting Allocation[{ufmt(TOTSIZE)}B]")
    start_time = datetime.now()

    hand_batches = torch.zeros((NB_ROUNDS, NB_CARDS, NB_CARDSETS, NB_CARDS))
    expectations = torch.empty((NB_ROUNDS, NB_CARDS, NB_TEAMS))

    duration = (datetime.now() - start_time).total_seconds()
    print(f"Allocation => {duration:.3g}s ({ufmt(TOTSIZE / duration)}B/s)")

    print(f"Starting Generation[{ufmt(NB_ROUNDS, False)}r]")
    start_time = datetime.now()

    gengames(hand_batches, expectations)

    duration = (datetime.now() - start_time).total_seconds()
    print(
        f"Generation => {duration:.3g}s ({ufmt(NB_ROUNDS / duration, False)}r/s)")

    print(f"Starting Output[{ufmt(TOTSIZE)}B]")
    start_time = datetime.now()

    save([hand_batches[:NB_TR_RNDS], expectations[:NB_TR_RNDS]],
         "training-couples.pt")
    save([hand_batches[NB_TR_RNDS:], expectations[NB_TR_RNDS:]], "testing-couples.pt")

    duration = (datetime.now() - start_time).total_seconds()
    print(f"Output => {duration:.3g}s ({ufmt(TOTSIZE / duration)}B/s)")


if __name__ == '__main__':
    main()
