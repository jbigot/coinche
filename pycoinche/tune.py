#!/usr/bin/env python3

import os
from functools import partial
from multiprocessing import cpu_count

import torch
import torch.nn as nn
from torch.utils.data import ConcatDataset, DataLoader, TensorDataset, IterableDataset

import ray
from ray import tune
from ray.tune import CLIReporter
from ray.tune.schedulers import ASHAScheduler

from pycoinche.data import Producer, gengames_nn, game_shape, result_shape
from pycoinche.nets import CamiNN, Tunable5Layer
from pycoinche.optim import epoch_train, eval_nn, test_loss
from pycoinche.common import ufmt

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
PROD_PARAMS = '/gpfs/users/bigotj/coinche/wk/2022-05-15_16-26-1722798/model-025.pth'
# => data sizes
TRAIN_SIZE = 1024*1024  # 128*1024*1024  # 128Mih => 36GiB
VALID_SIZE = TRAIN_SIZE//4  # 32Mih  => 64MiB
NB_SUBEVAL = 32
EVAL_ROUNDS = VALID_SIZE//(game_shape[0]*NB_SUBEVAL)
# => training params
LOSS_FN = torch.nn.MSELoss()
MAX_EPOCHS = 20
NB_SAMPLES = 100

PROD_ROUNDS = 8*1024  # 32*1024  # 32kir => 1Mih => 9MiB


def prepdat(dat):
    xl = torch.empty((len(dat), *dat[0][0].shape),
                     device=DEVICE, dtype=torch.float)
    yl = torch.empty((len(dat), *dat[0][1].shape),
                     device=DEVICE, dtype=torch.float)
    for i, (x, y) in enumerate(dat):
        xl[i] = x
        yl[i] = y
    return xl, yl


def tun_dset_train(config, trainset, validset, checkpoint_dir=None):
    net = Tunable5Layer(**config).to(DEVICE)

    optimizer = torch.optim.SGD(
        net.parameters(), lr=config["lr"], momentum=0.9)

    if checkpoint_dir:
        model_state, optimizer_state = torch.load(
            os.path.join(checkpoint_dir, "checkpoint"))
        net.load_state_dict(model_state)
        optimizer.load_state_dict(optimizer_state)

    trainloader = DataLoader(trainset,
                             batch_size=2**int(config["batch_size"]),
                             collate_fn=prepdat,
                             num_workers=2,
                             shuffle=True)

    validloader = DataLoader(validset,
                             batch_size=2**int(config["batch_size"]),
                             collate_fn=prepdat,
                             num_workers=2,
                             shuffle=True)
    for epoch in range(MAX_EPOCHS):  # loop over the dataset multiple times
        net = epoch_train(trainloader, net, loss_fn=LOSS_FN,
                          optimizer=optimizer)
        val_loss = test_loss(validloader, net, loss_fn=LOSS_FN)

        win_ratio, _ = eval_nn(EVAL_ROUNDS, net, device=DEVICE,
                               nb_subeval=NB_SUBEVAL)
        with tune.checkpoint_dir(epoch) as checkpoint_dir:
            path = os.path.join(checkpoint_dir, "checkpoint")
            torch.save((net.state_dict(), optimizer.state_dict()), path)
        tune.report(loss=val_loss, win_ratio=win_ratio)


class RayProxyDataset:
    def __init__(self, dset):
        super(RayProxyDataset).__init__()
        self.dset_ref = ray.put(dset)
        self.__cached_dset = None

    def _ds(self):
        if self.__cached_dset is None:
            self.__cached_dset = ray.get(self.dset_ref)
        return self.__cached_dset

    def __iter__(self):
        return iter(self._ds())

    def __getitem__(self, key):
        return self._ds()[key]

    def __len__(self):
        return len(self._ds())

    def __getstate__(self):
        state = self.__dict__.copy()
        del state["__cached_dset"]
        return state

    def __setstate__(self, state):
        self.__dict__.update(state)
        self.__cached_dset = None


def gen_data(nb_hands, gen_func, prod_rounds=PROD_ROUNDS):
    assert nb_hands % (prod_rounds*game_shape[0]) == 0, "Invalid size"
    repeat = nb_hands//(prod_rounds*game_shape[0])
    gs = (prod_rounds,) + game_shape
    rs = (prod_rounds,) + result_shape
    all_dsets = []
    for id in range(repeat):
        states = torch.zeros(gs, dtype=torch.int8)
        expect = torch.empty(rs, dtype=torch.uint8)
        gen_func(states, expect)
        dset = RayProxyDataset(TensorDataset(states.view(gs[0]*gs[1], *gs[2:]),
                                             expect.view(rs[0]*rs[1], *rs[2:])))
        all_dsets.append(dset)
        print(f"({ufmt(prod_rounds*game_shape[0]*(id+1))}h/{ufmt(nb_hands)}h) ",
              end='',
              flush=True)
    print(flush=True)
    return ConcatDataset(all_dsets)


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"PROD_PARAMS = {PROD_PARAMS}")
    print(f"TRAIN_SIZE = {TRAIN_SIZE}")
    print(f"VALID_SIZE = {VALID_SIZE}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"EVAL_ROUNDS = {EVAL_ROUNDS}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"NB_SAMPLES = {NB_SAMPLES}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")

    prod_model = CamiNN()
    prod_model.load_state_dict(torch.load(PROD_PARAMS))
    gen_func = gengames_nn(prod_model, PROD_DEVICE)
    print("Gen trainset ", end='', flush=True)
    trainset = gen_data(TRAIN_SIZE, gen_func)
    print("Gen validset ", end='', flush=True)
    validset = gen_data(VALID_SIZE, gen_func)

    config = {
        "l1s": tune.randint(2, 13),
        "l1d": tune.loguniform(1e-3, .9),
        "l1n": tune.randint(0, 6),
        "l2s": tune.randint(2, 13),
        "l2d": tune.loguniform(1e-3, .9),
        "l2n": tune.randint(0, 6),
        "l3s": tune.randint(2, 13),
        "l3d": tune.loguniform(1e-3, .9),
        "l3n": tune.randint(0, 6),
        "l4s": tune.randint(2, 13),
        "l4d": tune.loguniform(1e-3, .9),
        "l4n": tune.randint(0, 6),
        "l5s": tune.randint(2, 13),
        "l5d": tune.loguniform(1e-3, .9),
        "l5n": tune.randint(0, 6),
        "lr": tune.loguniform(1e-5, 1e-1),
        "momentum": tune.uniform(0, .99),
        "batch_size": tune.randint(4, 10),
    }
    scheduler = ASHAScheduler(
        metric="win_ratio",
        mode="max",
        max_t=MAX_EPOCHS,
        grace_period=1,
        reduction_factor=2)
    reporter = CLIReporter(
        metric_columns=["loss", "win_ratio", "training_iteration"])
    result = tune.run(
        partial(tun_dset_train, trainset=trainset, validset=validset),
        resources_per_trial={"cpu": 4, "gpu": .5},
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
