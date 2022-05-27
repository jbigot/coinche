#!/usr/bin/env python3

import gc
import time
from copy import deepcopy
from datetime import datetime
from multiprocessing import cpu_count
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

import torch
from torchinfo import summary

from .common import ufmt
from .data import game_shape, gengames_nn, result_shape, suite_shuffle, tensors_to_loader
from .nets import ConviNet2 as CoincheNet
from .optim import dset_train, eval_vs


class PARAMS:

    # => Device related stuff
    DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
    DEVICE = torch.device(DEVICE)
    PROD_DEVICE = torch.device("cpu")
    MINR = cpu_count()*16

    # => training params
    LOSS_FN = torch.nn.MSELoss()
    LR = 3e-3
    NMODELS = 8
    MAX_EPOCH_INC = 10
    MAX_EPOCHS = MAX_EPOCH_INC*MAX_EPOCH_INC
    NB_HYPER_EPOCHS = 1024

    # => data sizes
    SUITE_SHUFFLE = True
    HBYR = game_shape[0] * (6 if SUITE_SHUFFLE else 1)
    VALID_HANDS = 128*1024*HBYR
    VALID_HANDS = ((VALID_HANDS+MINR*HBYR-1)//(MINR*HBYR))*MINR*HBYR
    TRAIN_HANDS = VALID_HANDS*4
    EVAL_ROUNDS = VALID_HANDS // HBYR
    BATCH_SIZE = 16*1024

    @staticmethod
    def print():
        print()
        for k, v in PARAMS.__dict__.items():
            if k[0] != '_' and k != 'print':
                if isinstance(v, int):
                    v = ufmt(v)
                print(f"{k}: {v}")
        print()


def gen_tensor(prod_hands, gen_func):
    prod_rounds = (prod_hands+PARAMS.HBYR-1) // PARAMS.HBYR
    prod_rounds = (prod_rounds+PARAMS.MINR-1)//PARAMS.MINR
    prod_rounds = prod_rounds * PARAMS.MINR
    ressize = (prod_rounds*game_shape[0]) // PARAMS.BATCH_SIZE
    ressize = ressize * PARAMS.BATCH_SIZE
    ssh = (prod_rounds,) + game_shape
    states = torch.zeros(ssh, dtype=torch.int8)
    esh = (prod_rounds,) + result_shape
    expect = torch.empty(esh, dtype=torch.uint8)
    time.sleep(1e-5)
    gen_func(states, expect)
    time.sleep(1e-5)
    states, expect = states.flatten(end_dim=1), expect.flatten(end_dim=1)
    return states[:ressize], expect[:ressize]


def do_gen(models, ratio):
    importance = ratio.sum(1)/ratio.sum((0, 1))
    train_states = []
    train_expect = []
    valid_states = []
    valid_expect = []
    for mod, imp in zip(models, importance):
        states, expect = gen_tensor(int(PARAMS.TRAIN_HANDS*imp.item()),
                                    gengames_nn(mod[1], PARAMS.PROD_DEVICE))
        train_states.append(states)
        train_expect.append(expect)
        states, expect = gen_tensor(int(PARAMS.VALID_HANDS*imp.item()),
                                    gengames_nn(mod[1], PARAMS.PROD_DEVICE))
        valid_states.append(states)
        valid_expect.append(expect)
    train_states = torch.cat(train_states)
    train_expect = torch.cat(train_expect)
    valid_states = torch.cat(valid_states)
    valid_expect = torch.cat(valid_expect)
    if PARAMS.SUITE_SHUFFLE:
        train_states, train_expect = suite_shuffle(train_states, train_expect)
        valid_states, valid_expect = suite_shuffle(valid_states, valid_expect)
    train_states = train_states.to(PARAMS.DEVICE)
    train_expect = train_expect.to(PARAMS.DEVICE)
    valid_states = valid_states.to(PARAMS.DEVICE)
    valid_expect = valid_expect.to(PARAMS.DEVICE)
    train_loader = tensors_to_loader(
        train_states, train_expect, PARAMS.BATCH_SIZE)
    valid_loader = tensors_to_loader(
        valid_states, valid_expect, PARAMS.BATCH_SIZE)
    return train_loader, valid_loader


def do_train(train_loader, valid_loader, hepoch):
    newmodel = CoincheNet(f"{hepoch:0>3d}").to(PARAMS.DEVICE)
    optimizer = torch.optim.SGD(newmodel.parameters(),
                                lr=PARAMS.LR,
                                momentum=PARAMS.LR,
                                weight_decay=PARAMS.LR)
    newmodel = dset_train(train_loader, valid_loader, newmodel,
                          max_epochs=PARAMS.MAX_EPOCHS,
                          max_epoch_inc=PARAMS.MAX_EPOCH_INC,
                          loss_fn=PARAMS.LOSS_FN,
                          optimizer=optimizer,
                          verbose=2,
                          )
    print()
    return newmodel


def storemodel(newmodel):
    newmodel.to(PARAMS.PROD_DEVICE)
    newmodel = torch.jit.script(newmodel)
    newmodel.eval()
    return torch.jit.optimize_for_inference(newmodel)


def do_replace(models, ratio, newmodel, newname):
    evict = ratio.sum(1).argmin()
    print(f"   => eviction of m{models[evict][0]}")
    models = models[:evict]+models[evict+1:]
    ratio = torch.cat([ratio[:evict], ratio[evict+1:]])
    ratio = torch.cat([ratio[:, :evict], ratio[:, evict+1:]], 1)
    eval = torch.empty((len(models), ))
    for mid, omod in enumerate(models):
        print(f"   * Eval vs. m{omod[0]}:", end='', flush=True)
        eval[mid] = eval_vs(PARAMS.EVAL_ROUNDS, newmodel, omod[1],
                            device=PARAMS.PROD_DEVICE, verbose=0)[0]
        print(f" {eval[mid]*100:.4g}%", flush=True)
    ratio = torch.cat([ratio, (1-eval)[:, None]], 1)
    eval = torch.cat([(eval), torch.full((1,), .5)])
    ratio = torch.cat([ratio, eval[None, :]])
    models.append((newname, storemodel(newmodel)))
    return models, ratio


def main():
    print(f"memory_allocated: {torch.cuda.memory_allocated()}")
    print(f"memory_reserved: {torch.cuda.memory_reserved()}")

    PARAMS.print()
    with torch.no_grad():
        summary(CoincheNet(), input_size=(1,)+game_shape)

    print(f"memory_allocated: {torch.cuda.memory_allocated()}")
    print(f"memory_reserved: {torch.cuda.memory_reserved()}")

    models = [('000', storemodel(CoincheNet())) for N in range(PARAMS.NMODELS)]
    ratio = torch.full((len(models), len(models)), .5)

    gc.collect()
    torch.cuda.empty_cache()
    print(f"memory_allocated: {torch.cuda.memory_allocated()}")
    print(f"memory_reserved: {torch.cuda.memory_reserved()}")

    with ThreadPoolExecutor(max_workers=1) as executor:

        nextloader = executor.submit(do_gen, deepcopy(models), deepcopy(ratio))

        for hepoch in range(1, PARAMS.NB_HYPER_EPOCHS):
            print(f"\n\n # Hyper epoch {hepoch}...\n\n")

            print(f" ##{hepoch} Generating... ", flush=True)

            print(f"memory_allocated: {torch.cuda.memory_allocated()}")
            print(f"memory_reserved: {torch.cuda.memory_reserved()}")

            train_loader, valid_loader = nextloader.result()
            nextloader = executor.submit(do_gen,
                                         deepcopy(models), deepcopy(ratio))
            gc.collect()
            torch.cuda.empty_cache()
            print(f"memory_allocated: {torch.cuda.memory_allocated()}")
            print(f"memory_reserved: {torch.cuda.memory_reserved()}")

            print()

            print(f" ##{hepoch} Training... ", end='', flush=True)
            newmodel = do_train(train_loader, valid_loader, hepoch)
            print()

            print(f" ##{hepoch} Replacing... ", flush=True)
            models, ratio = do_replace(models, ratio, newmodel, f"{hepoch:0>3d}")
            print()

            torch.save(newmodel.state_dict(), f"model-{hepoch:0>3d}.pth")


if __name__ == '__main__':
    main()
