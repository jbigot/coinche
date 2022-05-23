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

from pycoinche.data import Producer, game_shape, gengames_nn, result_shape, tensors_to_loader
from pycoinche.nets import CamiNet, Tunable5Layer
from pycoinche.optim import epoch_train, eval_nn, test_loss
from pycoinche.common import ufmt

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
PROD_PARAMS = '/gpfs/users/bigotj/coinche/wk/2022-05-15_16-26-1722798/model-025.pth'
RESOURCES_PER_TRIAL = {"cpu": 8, "gpu": 1} if torch.cuda.is_available() else {
    "cpu": 2, "gpu": 0}
# => data sizes
TRAIN_HANDS = 16*1024*1024  # 4Mih => 1.1GiB
VALID_HANDS = TRAIN_HANDS//4  # 1Mih  => 288MiB
NB_SUBEVAL = 32
EVAL_ROUNDS = VALID_HANDS//(game_shape[0]*NB_SUBEVAL*32)
# => training params
LOSS_FN = torch.nn.MSELoss()
MAX_EPOCHS = 20
NB_SAMPLES = 1000

# 32kir => 1Mih => 288MiB
PROD_ROUNDS = min(32*1024, VALID_HANDS//game_shape[0])

CONFIG = {
    "l1s": tune.randint(5, 12),
    "l1d": tune.loguniform(1e-3, .9),
    "l1n": tune.randint(0, 3),
    "l2s": tune.randint(5, 12),
    "l2d": tune.loguniform(1e-3, .9),
    "l2n": tune.randint(0, 3),
    "l3s": tune.randint(5, 12),
    "l3d": tune.loguniform(1e-3, .9),
    "l3n": tune.randint(0, 3),
    "l4s": tune.randint(5, 12),
    "l4d": tune.loguniform(1e-3, .9),
    "l4n": tune.randint(0, 3),
    "l5s": tune.randint(5, 12),
    "l5d": tune.loguniform(1e-3, .9),
    "l5n": tune.randint(0, 3),
    "lr": tune.loguniform(1e-5, 1e-1),
    "momentum": tune.uniform(0, .99),
    "batch_size": tune.randint(7, 10),
}

assert TRAIN_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"
assert VALID_HANDS % (PROD_ROUNDS*game_shape[0]) == 0, "Error"


_gpu_data = {}


def loader_from_ref(ref, batch_size):
    tensors = _gpu_data.get(ref, None)
    if tensors is None:
        inputs_tensor, expect_tensor = ray.get(ref)
        inputs_tensor = inputs_tensor.to(DEVICE, non_blocking=True)
        expect_tensor = expect_tensor.to(DEVICE, non_blocking=True)
        _gpu_data[ref] = inputs_tensor, expect_tensor
    else:
        inputs_tensor, expect_tensor = tensors
    return tensors_to_loader(inputs_tensor, expect_tensor, batch_size)


def tun_dset_train(config, trainref, validref, ckptdir=None):

    start_time = datetime.now()
    trainloader = loader_from_ref(trainref, 2**int(config["batch_size"]))
    validloader = loader_from_ref(validref, 2**int(config["batch_size"]))
    print(f"fetch time: {(datetime.now()-start_time).total_seconds():.2g}s")

    start_time = datetime.now()
    net = Tunable5Layer(**config).to(DEVICE)

    optimizer = torch.optim.SGD(net.parameters(),
                                lr=config["lr"],
                                momentum=config["momentum"])

    if ckptdir:
        mst, ost = torch.load(os.path.join(ckptdir, "checkpoint"))
        mst = mst.to(DEVICE)
        net.load_state_dict(mst)
        optimizer.load_state_dict(ost)
    print(f"init time: {(datetime.now()-start_time).total_seconds():.2g}s")

    for epoch in range(MAX_EPOCHS):
        net = epoch_train(trainloader, net,
                          loss_fn=LOSS_FN,
                          optimizer=optimizer,
                          verbose=2,
                          )

        start_time = datetime.now()
        with tune.checkpoint_dir(epoch) as ckptdir:
            path = os.path.join(ckptdir, "checkpoint")
            torch.save((net.state_dict(), optimizer.state_dict()), path)
            print(f" ***** epoch {epoch}, ckpt done in "
                  f"{(datetime.now()-start_time).total_seconds():.2g}s", flush=True)

        start_time = datetime.now()
        loss = test_loss(validloader, net, loss_fn=LOSS_FN)
        if np.isnan(loss):
            print(f" ***** epoch {epoch}, "
                  "!!! NAN detected in valid loss !!! *****", flush=True)
            tune.report(loss=math.inf, win_ratio=0)
            return
        print(f" ***** epoch {epoch}, loss={loss} in "
              f"{(datetime.now()-start_time).total_seconds():.2g}s", flush=True)

        start_time = datetime.now()
        win_ratio, win_stddev = eval_nn(EVAL_ROUNDS, net,
                                        device=PROD_DEVICE,
                                        nb_subeval=NB_SUBEVAL,
                                        verbose=0)
        print(f" ***** epoch {epoch}, win_ratio={win_ratio*100:.3g}% "
              f"(±{win_stddev*100:.2g}) in "
              f"{(datetime.now()-start_time).total_seconds():.2g}s")

        tune.report(loss=loss, win_ratio=win_ratio)


def gen_data(nb_hands, gen_func, prod_rounds=PROD_ROUNDS):
    assert nb_hands % (prod_rounds*game_shape[0]) == 0, "Invalid size"
    pin_mem = True if torch.cuda.is_available() else False
    repeat = nb_hands//(prod_rounds*game_shape[0])
    ssh = (repeat, prod_rounds) + game_shape
    all_states = torch.zeros(ssh, dtype=torch.int8, pin_memory=pin_mem)
    esh = (repeat, prod_rounds) + result_shape
    all_expect = torch.empty(esh, dtype=torch.uint8, pin_memory=pin_mem)
    for id in range(repeat):
        gen_func(all_states[id], all_expect[id])
        print(f"({ufmt((id+1)*ssh[1]*ssh[2])}h/{ufmt(nb_hands)}h) ",
              end='', flush=True)
    all_states = all_states.view(ssh[0]*ssh[1]*ssh[2], *ssh[3:])
    all_expect = all_expect.view(esh[0]*esh[1]*esh[2], *esh[3:])
    print(flush=True)
    return all_states, all_expect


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
    print(f"CONFIG = {CONFIG}")

    # TODO: ray.init()

    prod_model = CamiNet()
    if os.path.isfile(PROD_PARAMS):
        prod_model.load_state_dict(torch.load(PROD_PARAMS))
    gen_func = gengames_nn(prod_model, PROD_DEVICE)
    print("Gen trainset ", end='', flush=True)
    trainref = ray.put(gen_data(TRAIN_HANDS, gen_func))
    print("Gen validset ", end='', flush=True)
    validref = ray.put(gen_data(VALID_HANDS, gen_func))

    scheduler = ASHAScheduler(
        metric="loss",
        mode="min",
        max_t=MAX_EPOCHS,
        grace_period=1,
        reduction_factor=2)
    # reporter = CLIReporter(
    # metric_columns=["loss", "win_ratio", "training_iteration"])
    result = tune.run(
        partial(tun_dset_train, trainref=trainref, validref=validref),
        resources_per_trial=RESOURCES_PER_TRIAL,
        config=CONFIG,
        num_samples=NB_SAMPLES,
        scheduler=scheduler,
        local_dir='.',
        # progress_reporter=reporter,
    )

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
