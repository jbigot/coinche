#!/usr/bin/env python3

import torch

from copy import deepcopy
from multiprocessing import cpu_count
from pathlib import Path
from torchinfo import summary

from pycoinche.data import Producer, gengames, gengames_nn
from pycoinche.nets import SkinnyNN2 as CoincheNN
from pycoinche.optim import dset_train, eval_nn, full_train

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
# => data sizes
TRAIN_SIZE = 6*1024*1024
TEST_SIZE = 768*1024
EVAL_SIZE = 4*1024
NB_SUBEVAL = 16
MB_SIZE = 512
# => training params
LOSS_FN = torch.nn.MSELoss()
LEARNING_RATE = 1e-3
MAX_EPOCHS = 10
MAX_EPOCH_INC = 0
MAX_DSETS = 7
MAX_DSET_INC = 3
MAX_PRE_DSETS = MAX_DSETS
NB_HYPER_EPOCHS = 200
REPLACE_PERIOD = 20

prod_rounds = cpu_count()*16
prod_rounds = ((((TEST_SIZE+6*32*prod_rounds-1) // (prod_rounds*6*32)))
               * prod_rounds)
window = (TRAIN_SIZE + prod_rounds*32*6-1) // (prod_rounds*32*6)


def do_train(datagen, model, id, factor=1,):
    optimizer = torch.optim.SGD(model.parameters(), lr=LEARNING_RATE)
    model = full_train(datagen,
                       model,
                       loss_fn=LOSS_FN,
                       optimizer=optimizer,
                       train_size=TRAIN_SIZE,
                       test_size=TEST_SIZE,
                       mb_size=MB_SIZE,
                       max_dsets=MAX_DSETS*factor,
                       max_dset_inc=MAX_DSET_INC*factor,
                       max_epochs=MAX_EPOCHS,
                       max_epoch_inc=MAX_EPOCH_INC,
                       save=f"model{id}",
                       )
    print()
    return model


def do_init(datagen, file=None):
    if file is not None:
        file = Path(file)
        if file.is_file():
            model = CoincheNN()
            model.load_state_dict(torch.load(file))
    with Producer(window=window, prod_rounds=prod_rounds, gen_func=gengames) as datagen:
        model = CoincheNN()
        model.to(DEVICE)
        optimizer = torch.optim.SGD(model.parameters(), lr=LEARNING_RATE*1e-4)
        model = full_train(datagen,
                           model,
                           loss_fn=LOSS_FN,
                           optimizer=optimizer,
                           train_size=2*TRAIN_SIZE,
                           test_size=TEST_SIZE,
                           mb_size=MB_SIZE//2,
                           max_dsets=MAX_PRE_DSETS,
                           max_dset_inc=0,
                           max_epochs=1,
                           save=f"model0-pre",
                           )
    return model


def do_eval(model, id):
    print(f" ## Eval({id})", end='', flush=True)
    eval_mean, eval_std = eval_nn(EVAL_SIZE,
                                  model,
                                  nb_subeval=NB_SUBEVAL,
                                  device=PROD_DEVICE)
    print(f" {eval_mean*100:5.4g}% (±{eval_std*100:4.3g})", flush=True)
    return eval_mean


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"TRAIN_SIZE = {TRAIN_SIZE}")
    print(f"TEST_SIZE = {TEST_SIZE}")
    print(f"EVAL_SIZE = {EVAL_SIZE}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"MB_SIZE = {MB_SIZE}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"LEARNING_RATE = {LEARNING_RATE}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"MAX_EPOCH_INC = {MAX_EPOCH_INC}")
    print(f"MAX_DSETS = {MAX_DSETS}")
    print(f"MAX_DSET_INC = {MAX_DSET_INC}")
    print(f"NB_HYPER_EPOCHS = {NB_HYPER_EPOCHS}")
    print(f"REPLACE_PERIOD = {REPLACE_PERIOD}")
    summary(CoincheNN())
    print(f"prod_rounds = {prod_rounds}")
    print(f"window = {window}")

    print(f"\n\n # Initialization...\n")
    model = do_init(datagen)
    best_win_rate = do_eval(model, "pre")
    print()

    model_bis = None
    prod_model = model
    for hepoch in range(NB_HYPER_EPOCHS):
        with Producer(window=window,
                      prod_rounds=prod_rounds,
                      gen_func=gengames_nn(prod_model, PROD_DEVICE)) as datagen:

            print(f"\n\n # Hyper epoch {hepoch+1}...\n")

            print(f" ## Training", flush=True)
            model = do_train(datagen, model, f"{hepoch+1:0>2d}")

            if hepoch % REPLACE_PERIOD == REPLACE_PERIOD-1:
                print(f"\n ## Training (bis)", flush=True)
                model_bis = do_train(datagen,
                                     do_init(datagen),
                                     f"bis-{hepoch+1:0>2d}",
                                     2)

        win_rate = do_eval(model, f"{hepoch+1}")
        if model_bis is not None:
            print()
            win_rate_bis = do_eval(model_bis, f"{hepoch+1}-bis")
            if win_rate_bis > win_rate:
                model = model_bis
                win_rate = win_rate_bis
                print("\n ## Update model = modelbis", flush=True)
            model_bis = None
        if win_rate > best_win_rate:
            best_win_rate = win_rate
            prod_model = deepcopy(model)

        torch.save(model.state_dict(), f"model-{hepoch+1:0>3d}.pth")


if __name__ == '__main__':
    main()
