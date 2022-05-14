#!/usr/bin/env python3

import torch
from multiprocessing import cpu_count
from pycoinche.common import DroppingNN, Producer, eval_nn, full_train, gengames_nn
from torch import nn


# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
# => data sizes
TRAIN_SIZE = 6*1024*1024
TEST_SIZE = 768*1024
EVAL_SIZE = 8*1024
NB_SUBEVAL = 8
MB_SIZE = 512
# => training params
LOSS_FN = nn.MSELoss()
LEARNING_RATE = 5e-4
MAX_EPOCHS = 5
MAX_EPOCH_INC = 0
MAX_DSETS = 100
MAX_DSET_INC = 6
NB_HYPER_EPOCHS = 100
# => hyper_params
L1_SIZE = 256
L2_SIZE = 2048


def do_train(producer, model, id, factor=1,):
    model = full_train(producer,
                       model,
                       loss_fn=LOSS_FN,
                       optimizer=torch.optim.SGD(model.parameters(),
                                                 lr=LEARNING_RATE),
                       train_size=TRAIN_SIZE,
                       test_size=TEST_SIZE,
                       mb_size=MB_SIZE,
                       max_dsets=MAX_DSETS*factor,
                       max_dset_inc=MAX_DSET_INC*factor,
                       max_epochs=MAX_EPOCHS,
                       max_epoch_inc=MAX_EPOCH_INC,
                       device=DEVICE,
                       save=f"model{id}",
                       )
    print()
    return model


def do_eval(model, id):
    print(f" ## Eval(#{id})", end='', flush=True)
    eval_mean, eval_std = eval_nn(
        EVAL_SIZE, model, nb_subeval=NB_SUBEVAL, device=DEVICE)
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
    print(f"L1_SIZE = {L1_SIZE}")
    print(f"L2_SIZE = {L2_SIZE}")

    prod_rounds = cpu_count()*16
    prod_rounds = ((TEST_SIZE+6*32*prod_rounds-1) //
                   (prod_rounds*6*32))*prod_rounds
    window = (TRAIN_SIZE + prod_rounds*32*6-1) // (prod_rounds*32*6)
    print(f"prod_rounds = {prod_rounds}")
    print(f"window = {window}")

    model = DroppingNN(L1_SIZE, L2_SIZE)
    model.to(DEVICE)
    new_model = None
    for hepoch in range(NB_HYPER_EPOCHS):
        with Producer(window=window,
                      prod_rounds=prod_rounds,
                      gen_func=gengames_nn(model, PROD_DEVICE)) as producer:

            if hepoch > 0:
                eval = do_eval(model, f"{hepoch}")
                if new_model is not None:
                    print()
                    new_eval = do_eval(new_model, f"{hepoch}-bis")
                    if new_eval > eval:
                        model = new_model
                        print("\n ## Update model = modelbis", flush=True)
                    new_model = None

                torch.save(model.state_dict(), f"model-{hepoch:0>3d}.pth")

            print(f"\n\n # Hyper epoch {hepoch+1}...\n")
            print(f" ## Training", flush=True)
            model = do_train(producer, model, f"{hepoch:0>2d}")

            if hepoch % 3 == 2:
                print()
                new_model = DroppingNN(L1_SIZE, L2_SIZE)
                new_model.to(DEVICE)
                print(f" ## Training (bis)", flush=True)
                new_model = do_train(producer,
                                     new_model,
                                     f"bis-{hepoch:0>2d}",
                                     2)

    torch.save(model.state_dict(), f"model-{NB_HYPER_EPOCHS:0>3d}.pth")


if __name__ == '__main__':
    main()
