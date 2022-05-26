#!/usr/bin/env python3

from copy import deepcopy
from datetime import datetime
from multiprocessing import cpu_count
from pathlib import Path

import torch
from torchinfo import summary

from .data import Producer, game_shape, gengames, gengames_nn, result_shape
from .nets import ConviNet2 as CoincheNN
from .optim import dset_train, eval_nn, full_train, test_loss


# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
# => training params
LOSS_FN = torch.nn.MSELoss()
LEARNING_RATE = 1e-3
MOMENTUM = .9
MAX_EPOCHS = 50
MAX_EPOCH_INC = 10
MAX_DSETS = 30
MAX_DSET_INC = 5
NB_HYPER_EPOCHS = 1000
REPLACE_PERIOD = 20
# => data sizes
SUITE_SHUFFLE = True
HBYR = game_shape[0] * (6 if SUITE_SHUFFLE else 1)
MINR = cpu_count()*16
VALID_HANDS = 128*1024*HBYR
VALID_HANDS = ((VALID_HANDS+MINR-1)//MINR)*MINR
TRAIN_HANDS = VALID_HANDS*4
PROD_ROUNDS = VALID_HANDS//(HBYR*2)
WINDOW = 2*TRAIN_HANDS//(PROD_ROUNDS*HBYR)
NB_SUBEVAL = 8
EVAL_ROUNDS = VALID_HANDS + 4*HBYR*NB_SUBEVAL*MINR - 1
EVAL_ROUNDS = EVAL_ROUNDS // (4*HBYR*NB_SUBEVAL*MINR)
EVAL_ROUNDS = EVAL_ROUNDS * MINR
BATCH_SIZE = 16*1024


assert TRAIN_HANDS % (
    PROD_ROUNDS*HBYR) == 0, f"{TRAIN_HANDS}/{PROD_ROUNDS*HBYR}"
assert VALID_HANDS % (
    PROD_ROUNDS*HBYR) == 0, f"{VALID_HANDS} vs. {PROD_ROUNDS*HBYR}"
assert PROD_ROUNDS % MINR == 0, f"{PROD_ROUNDS} vs. {MINR}"


def do_train(datagen, model, *, lr=LEARNING_RATE, momentum=MOMENTUM, **kwargs):
    kwargs = dict({
        'loss_fn': LOSS_FN,
        'optimizer_fn': lambda params: torch.optim.SGD(params, lr=lr, momentum=lr, weight_decay=lr),
        'train_size': TRAIN_HANDS,
        'test_size': VALID_HANDS,
        'mb_size': BATCH_SIZE,
        'max_dsets': MAX_DSETS,
        'max_dset_inc': MAX_DSET_INC,
        'max_epochs': MAX_EPOCHS,
        'max_epoch_inc': MAX_EPOCH_INC,
        'verbose': 2,
    }, **kwargs)
    model = full_train(datagen, model, **kwargs)
    print()
    return model


def do_init(file=None):
    model = CoincheNN()
    model.to(DEVICE)
    if file is not None and Path(file).is_file():
        model.load_state_dict(torch.load(file))
        return model
    return model


def do_eval(model, id):
    model = torch.jit.script(deepcopy(model))
    model.eval()
    model.to(PROD_DEVICE)
    model = torch.jit.optimize_for_inference(model)

    print(f" ## Eval({id})", end='', flush=True)
    eval_mean, eval_std = eval_nn(EVAL_ROUNDS,
                                  model,
                                  nb_subeval=NB_SUBEVAL,
                                  device=PROD_DEVICE)
    print(f" {eval_mean*100:.4g}% (±{eval_std*100:.3g})  ", flush=True)
    return eval_mean


def do_perf(model, device):
    model = torch.jit.script(deepcopy(model))
    model.eval()
    model.to(device)
    model = torch.jit.optimize_for_inference(model)

    print(f" ## Eval on {device} ", end='', flush=True)
    start_time = datetime.now()
    res, _ = eval_nn(EVAL_ROUNDS*NB_SUBEVAL, model,
                     nb_subeval=1, device=device)
    duration = (datetime.now()-start_time).total_seconds()
    print(f" {res*100:.4g}% in {duration:.4g}s", flush=True)
    return duration


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"LEARNING_RATE = {LEARNING_RATE}")
    print(f"MOMENTUM = {MOMENTUM}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"MAX_EPOCH_INC = {MAX_EPOCH_INC}")
    print(f"MAX_DSETS = {MAX_DSETS}")
    print(f"MAX_DSET_INC = {MAX_DSET_INC}")
    print(f"NB_HYPER_EPOCHS = {NB_HYPER_EPOCHS}")
    print(f"REPLACE_PERIOD = {REPLACE_PERIOD}")
    print(f"SUITE_SHUFFLE = {SUITE_SHUFFLE}")
    print(f"TRAIN_HANDS = {TRAIN_HANDS}")
    print(f"VALID_HANDS = {VALID_HANDS}")
    print(f"EVAL_ROUNDS = {EVAL_ROUNDS}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"BATCH_SIZE = {BATCH_SIZE}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")
    print(f"WINDOW = {WINDOW}")

    model = do_init()
    summary(model, input_size=(BATCH_SIZE,)+game_shape)

    global PROD_DEVICE
    if PROD_DEVICE != DEVICE:
        print(f"\n\n # Perf test...\n")
        prod_time = do_perf(model, PROD_DEVICE)
        norm_time = do_perf(model, DEVICE)
        if prod_time > norm_time:
            PROD_DEVICE = DEVICE
            print(f"\n ## using {PROD_DEVICE} for all")
        else:
            print(f"\n ## keeping {PROD_DEVICE} for generation")

    print(f"\n\n # Initialization...\n")
    with Producer(window=WINDOW,
                  prod_rounds=PROD_ROUNDS,
                  suite_shuffle=SUITE_SHUFFLE,
                  gen_func=gengames) as datagen:
        model = do_train(datagen, model, save="00")
    best_win_rate = do_eval(model, "pre")
    print()

    model_bis = None
    prod_model = deepcopy(model)
    for hepoch in range(NB_HYPER_EPOCHS):
        with Producer(window=WINDOW,
                      prod_rounds=PROD_ROUNDS,
                      suite_shuffle=SUITE_SHUFFLE,
                      gen_func=gengames_nn(prod_model, PROD_DEVICE)) as datagen:

            print(f"\n\n # Hyper epoch {hepoch+1}...\n")

            print(f" ## Training", flush=True)
            model = do_train(datagen, model, save=f"{hepoch+1:0>2d}")

            if hepoch % REPLACE_PERIOD == REPLACE_PERIOD-1:
                print(f"\n ## Training (bis{hepoch+1})", flush=True)
                model_bis = do_train(datagen,
                                     do_init(),
                                     max_dsets=3*MAX_DSETS,
                                     max_dset_inc=MAX_DSETS,
                                     save=f"modelbis-{hepoch+1:0>2d}")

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
            print(
                "\n\n # \033[92mUpdate prod_model = model\033[0m", flush=True)
            prod_model = deepcopy(model)

        torch.save(model.state_dict(), f"model-{hepoch+1:0>3d}.pth")


if __name__ == '__main__':
    main()
