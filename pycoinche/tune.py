#!/usr/bin/env python3

import os
from functools import partial
from multiprocessing import cpu_count

import torch
import torch.nn as nn

from ray import tune
from ray.tune import CLIReporter
from ray.tune.schedulers import ASHAScheduler

from pycoinche.data import Producer, gengames_nn
from pycoinche.nets import CamiNN, Tunable5Layer
from pycoinche.optim import epoch_train, eval_nn, test_loss

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
PROD_PARAMS = '/gpfs/users/bigotj/coinche/wk/2022-05-15_16-26-1722798/model-025.pth'
CACHE_SIZE = 8*(1024**2)  # 8 GiB
# => data sizes
TRAIN_SIZE = 6*32*8*1024  # 192Mih => 9.2GiB
TEST_SIZE = TRAIN_SIZE//4  # 48Mih => 84MiB
NB_SUBEVAL = 32
EVAL_SIZE = TEST_SIZE//(32*6*NB_SUBEVAL)
MB_SIZE = 512
# => training params
LOSS_FN = torch.nn.MSELoss()
MAX_EPOCHS = 3
NB_SAMPLES = 100

PROD_ROUNDS = 2*1024
WINDOW = 2


def tun_dset_train(config, trainloader, valloader, checkpoint_dir=None):
    net = Tunable5Layer(**config).to(DEVICE)

    optimizer = torch.optim.SGD(
        net.parameters(), lr=config["lr"], momentum=0.9)

    if checkpoint_dir:
        model_state, optimizer_state = torch.load(
            os.path.join(checkpoint_dir, "checkpoint"))
        net.load_state_dict(model_state)
        optimizer.load_state_dict(optimizer_state)

    for epoch in range(MAX_EPOCHS):  # loop over the dataset multiple times
        net = epoch_train(trainloader, net, loss_fn=LOSS_FN,
                          optimizer=optimizer)
        val_loss = test_loss(valloader, net, loss_fn=LOSS_FN)

        win_ratio, _ = eval_nn(EVAL_SIZE, net, device=DEVICE,
                               nb_subeval=NB_SUBEVAL)
        with tune.checkpoint_dir(epoch) as checkpoint_dir:
            path = os.path.join(checkpoint_dir, "checkpoint")
            torch.save((net.state_dict(), optimizer.state_dict()), path)
            with open(os.path.join(checkpoint_dir, "loss.txt"), 'w') as log:
                print("\nreport >>> ", val_loss,
                      win_ratio, file=log, flush=True)
        tune.report(loss=val_loss, win_ratio=win_ratio)


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"TRAIN_SIZE = {TRAIN_SIZE}")
    print(f"TEST_SIZE = {TEST_SIZE}")
    print(f"EVAL_SIZE = {EVAL_SIZE}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"MB_SIZE = {MB_SIZE}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")
    print(f"WINDOW = {WINDOW}")

    prod_model = CamiNN()
    prod_model.load_state_dict(torch.load(PROD_PARAMS))
    with Producer(window=WINDOW,
                  prod_rounds=PROD_ROUNDS,
                  gen_func=gengames_nn(prod_model, PROD_DEVICE)) as datagen:
        trainloader = datagen(TRAIN_SIZE, MB_SIZE,
                              cache_size=min(CACHE_SIZE, TRAIN_SIZE),
                              dtype=torch.float,
                              device=DEVICE,)
        valloader = datagen(TEST_SIZE, MB_SIZE,
                            cache_size=min(CACHE_SIZE, TEST_SIZE),
                            dtype=torch.float,
                            device=DEVICE,)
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
    }
    scheduler = ASHAScheduler(
        metric="win_ratio",
        mode="max",
        max_t=MAX_EPOCHS,
        grace_period=1,
        reduction_factor=2)
    reporter = CLIReporter(
        #parameter_columns=["l1s", "l1d", "l1n", "l2s", "l2d", "l2n", "l3s", "l3d", "l3n", "l4s", "l4d, l4n, l5s, l5d, l5n"],
        metric_columns=["loss", "win_ratio", "training_iteration"])
    result = tune.run(
        partial(tun_dset_train, trainloader=trainloader, valloader=valloader),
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

    best_ratio, best_std = eval_nn(EVAL_SIZE, best_trained_model,
                                   device=DEVICE, nb_subeval=NB_SUBEVAL)
    print(f"Best trial test set win ratio: {best_ratio} (±{best_std})")


if __name__ == '__main__':
    main()
