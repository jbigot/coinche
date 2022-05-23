#!/usr/bin/env python3

import os
import math
import numpy as np
from datetime import datetime
from functools import partial
from multiprocessing import cpu_count

import torch
import torch.nn as nn
from torch import Tensor
from torch.utils.data import ConcatDataset, DataLoader, TensorDataset

import ray
from ray import tune
from ray.tune import CLIReporter
from ray.tune.schedulers import ASHAScheduler

from pycoinche.data import Producer, game_shape, gengames_nn, result_shape
from pycoinche.nets import CamiNet, Tunable5Layer
from pycoinche.optim import epoch_train, eval_nn, test_loss
from pycoinche.common import ufmt

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
PROD_PARAMS = '/gpfs/users/bigotj/coinche/wk/2022-05-15_16-26-1722798/model-025.pth'
RESOURCES_PER_TRIAL = {"cpu": 8, "gpu": 1}
# => data sizes
TRAIN_HANDS = 4*1024*1024  # 4Mih => 1.1GiB
VALID_HANDS = TRAIN_HANDS//4  # 1Mih  => 288MiB
NB_SUBEVAL = 32
EVAL_ROUNDS = VALID_HANDS//(game_shape[0]*NB_SUBEVAL)
# => training params
LOSS_FN = torch.nn.MSELoss()
MAX_EPOCHS = 20
NB_SAMPLES = 1000

# 32kir => 1Mih => 288MiB
PROD_ROUNDS = min(32*1024, VALID_HANDS//game_shape[0])

assert TRAIN_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"
assert VALID_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"


def tun_dset_train(config, trainref, validref, ckptdir=None):

    start_time = datetime.now()

    trainset = ConcatDataset([TensorDataset(e[0].to(DEVICE, non_blocking=True),
                                            e[1].to(DEVICE, non_blocking=True))
                              for e in ray.get(trainref)])
    validset = ConcatDataset([TensorDataset(e[0].to(DEVICE, non_blocking=True),
                                            e[1].to(DEVICE, non_blocking=True))
                              for e in ray.get(validref)])

    fetch_time = datetime.now()

    print(f"fetch_time = {(fetch_time-start_time).total_seconds():.2g}s")

    net = Tunable5Layer(**config).to(DEVICE)

    optimizer = torch.optim.SGD(net.parameters(),
                                lr=config["lr"],
                                momentum=config["momentum"])

    if ckptdir:
        mst, ost = torch.load(os.path.join(ckptdir, "checkpoint"))
        mst = mst.to(DEVICE)
        net.load_state_dict(mst)
        optimizer.load_state_dict(ost)

    trainloader = DataLoader(trainset,
                             batch_size=2**int(config["batch_size"]),
                             # shuffle=True,
                             )

    validloader = DataLoader(validset,
                             batch_size=2**int(config["batch_size"]),
                             # shuffle=True,
                             )
    for epoch in range(MAX_EPOCHS):
        try:
            net = epoch_train(trainloader, net,
                              loss_fn=LOSS_FN,
                              optimizer=optimizer,
                              verbose=2,
                              )
        except RuntimeError as e:
            print(f" ***** epoch {epoch}, "
                  f"Error while running on {DEVICE}: {e} *****",
                  flush=True)
            raise

        with tune.checkpoint_dir(epoch) as ckptdir:
            path = os.path.join(ckptdir, "checkpoint")
            torch.save((net.state_dict(), optimizer.state_dict()), path)

        loss = test_loss(validloader, net, loss_fn=LOSS_FN)
        if np.isnan(loss):
            print(f" ***** epoch {epoch}, "
                  "!!! NAN detected in valid loss !!! *****", flush=True)
            tune.report(loss=math.inf, win_ratio=0)
            return

        win_ratio, win_stddev = eval_nn(EVAL_ROUNDS, net,
                                        device=PROD_DEVICE,
                                        nb_subeval=NB_SUBEVAL,
                                        verbose=0)
        print(f" ***** epoch {epoch}, loss={loss}, "
              f"win_ratio={win_ratio*100:.3g}% "
              f"(±{win_stddev*100:.2g}) *****")

        tune.report(loss=loss, win_ratio=win_ratio)


def gen_data(nb_hands, gen_func, prod_rounds=PROD_ROUNDS):
    assert nb_hands % (prod_rounds*game_shape[0]) == 0, "Invalid size"
    repeat = nb_hands//(prod_rounds*game_shape[0])
    gs = (prod_rounds,) + game_shape
    rs = (prod_rounds,) + result_shape
    pin_mem = True if torch.cuda.is_available() else False
    all_dsets = []
    for id in range(repeat):
        states = torch.zeros(gs, dtype=torch.int8, pin_memory=pin_mem)
        expect = torch.empty(rs, dtype=torch.uint8, pin_memory=pin_mem)
        gen_func(states, expect)
        dset = (states.view(gs[0]*gs[1], *gs[2:]),
                expect.view(rs[0]*rs[1], *rs[2:]))
        all_dsets.append(dset)
        print(f"({ufmt(prod_rounds*game_shape[0]*(id+1))}h/{ufmt(nb_hands)}h) ",
              end='',
              flush=True)
    print(flush=True)
    return all_dsets


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"PROD_PARAMS = {PROD_PARAMS}")
    print(f"RESOURCES_PER_TRIAL = {RESOURCES_PER_TRIAL}")
    print(f"TRAIN_HANDS = {TRAIN_HANDS}")
    print(f"VALID_HANDS = {VALID_HANDS}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"EVAL_ROUNDS = {EVAL_ROUNDS}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"NB_SAMPLES = {NB_SAMPLES}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")

    # TODO: ray.init()

    prod_model = CamiNet()
    prod_model.load_state_dict(torch.load(PROD_PARAMS))
    gen_func = gengames_nn(prod_model, PROD_DEVICE)
    print("Gen trainset ", end='', flush=True)
    trainref = ray.put(gen_data(TRAIN_HANDS, gen_func))
    print("Gen validset ", end='', flush=True)
    validref = ray.put(gen_data(VALID_HANDS, gen_func))

    config = {
        "l1s": tune.randint(2, 13),
        "l1d": tune.loguniform(1e-3, .9),
        "l1n": tune.randint(0, 3),
        "l2s": tune.randint(2, 13),
        "l2d": tune.loguniform(1e-3, .9),
        "l2n": tune.randint(0, 3),
        "l3s": tune.randint(2, 13),
        "l3d": tune.loguniform(1e-3, .9),
        "l3n": tune.randint(0, 3),
        "l4s": tune.randint(2, 13),
        "l4d": tune.loguniform(1e-3, .9),
        "l4n": tune.randint(0, 3),
        "l5s": tune.randint(2, 13),
        "l5d": tune.loguniform(1e-3, .9),
        "l5n": tune.randint(0, 3),
        "lr": tune.loguniform(1e-5, 1e-1),
        "momentum": tune.uniform(0, .99),
        "batch_size": tune.randint(7, 10),
    }
    scheduler = ASHAScheduler(
        metric="loss",
        mode="min",
        max_t=MAX_EPOCHS,
        grace_period=1,
        reduction_factor=2)
    reporter = CLIReporter(
        metric_columns=["loss", "win_ratio", "training_iteration"])
    result = tune.run(
        partial(tun_dset_train, trainref=trainref, validref=validref),
        resources_per_trial=RESOURCES_PER_TRIAL,
        config=config,
        num_samples=NB_SAMPLES,
        scheduler=scheduler,
        progress_reporter=reporter)

    best_trial = result.get_best_trial("win_ratio", "max", "last")

    if best_trial is None:
        print("No best trial found")
        return

    print(f"Best trial config: {best_trial.config}")
    print("Best trial final validation loss: "
          f"{best_trial.last_result['loss']}")
    print(f"Best trial final win ratio: {best_trial.last_result['win_ratio']}")

    best_trained_model = Tunable5Layer(**best_trial.config).to(DEVICE)

    best_checkpoint_dir = best_trial.checkpoint.value
    model_state, optimizer_state = torch.load(os.path.join(
        best_checkpoint_dir, "checkpoint"))
    best_trained_model.load_state_dict(model_state)

    best_ratio, best_std = eval_nn(EVAL_ROUNDS, best_trained_model,
                                   device=DEVICE, nb_subeval=NB_SUBEVAL)
    print(f"Best trial test set win ratio: {best_ratio} (±{best_std})")


if __name__ == '__main__':
    main()
