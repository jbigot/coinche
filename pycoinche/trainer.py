#!/usr/bin/env python3

import torch

from copy import deepcopy
from multiprocessing import cpu_count
from pathlib import Path
from torchinfo import summary

from pycoinche.data import Producer, game_shape, gengames, gengames_nn, result_shape
from pycoinche.nets import ConviNet as CoincheNN
from pycoinche.optim import dset_train, eval_nn, full_train, test_loss

HTOR = game_shape[0]*6

# parameters
# => Device used for training
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)
PROD_DEVICE = torch.device("cpu")
# => training params
LOSS_FN = torch.nn.MSELoss()
LEARNING_RATE = 1e-2
MOMENTUM = .9
MAX_EPOCHS = 3
MAX_EPOCH_INC = 0
MAX_DSETS = 10
MAX_DSET_INC = 10
PRE_TRAIN_RATIO = 5
NB_HYPER_EPOCHS = 1000
REPLACE_PERIOD = 20
# => data sizes
VALID_HANDS = 128*HTOR*cpu_count()*16
TRAIN_HANDS = VALID_HANDS*4
PROD_ROUNDS = VALID_HANDS//HTOR
WINDOW = (MAX_DSETS*TRAIN_HANDS + PROD_ROUNDS*HTOR - 1)//(PROD_ROUNDS*HTOR)
NB_SUBEVAL = 2
EVAL_ROUNDS = VALID_HANDS + 4*HTOR*NB_SUBEVAL*cpu_count()*16 - 1
EVAL_ROUNDS = EVAL_ROUNDS // (4*HTOR*NB_SUBEVAL*cpu_count()*16)
EVAL_ROUNDS = EVAL_ROUNDS * cpu_count()*16
BATCH_SIZE = 512


assert TRAIN_HANDS % (PROD_ROUNDS*HTOR) == 0, "Error"
assert VALID_HANDS % (PROD_ROUNDS*HTOR) == 0, "Error"
assert PROD_ROUNDS % (
    cpu_count()*16) == 0, f"Error {PROD_ROUNDS} vs. 16*{cpu_count()}={cpu_count()*16}"


class OptimizerGen:
    def __init__(self, lr, momentum=MOMENTUM):
        self.lr = lr
        self.momentum = momentum

    def __call__(self, params, ratio=None):
        if ratio is not None:
            if ratio > 1:
                print(f"decreasing learning rate: {self.lr} => {self.lr/ratio}")
                self.lr = self.lr/ratio
            if ratio < 1:
                newlr = self.lr*min(1.1, 1/ratio)
                print(f"increasing learning rate: {self.lr} => {newlr}")
                self.lr = newlr
        return torch.optim.SGD(
            params,
            lr=self.lr,
            momentum=self.momentum
        )


def do_train(datagen, model, *, lr=LEARNING_RATE, **kwargs):
    optimizer_fn = OptimizerGen(lr=lr, momentum=MOMENTUM)
    kwargs = dict({
        'loss_fn': LOSS_FN,
        'optimizer_fn': optimizer_fn,
        'train_size': TRAIN_HANDS,
        'test_size': VALID_HANDS,
        'mb_size': BATCH_SIZE,
        'max_dsets': MAX_DSETS,
        'max_dset_inc': MAX_DSET_INC,
        'max_epochs': MAX_EPOCHS,
        'max_epoch_inc': MAX_EPOCH_INC,
    }, **kwargs)
    model = full_train(datagen, model, **kwargs)
    print()
    return model


def do_init(pre_train=True, file=None):
    model = CoincheNN()
    model.to(DEVICE)
    if file is not None and Path(file).is_file():
        model.load_state_dict(torch.load(file))
        return model
    if pre_train:
        with Producer(window=WINDOW, prod_rounds=PROD_ROUNDS, gen_func=gengames) as datagen:
            return do_train(datagen, model,
                            save="0-pre",
                            lr=LEARNING_RATE*1e-4,
                            max_epochs=(MAX_EPOCHS+PRE_TRAIN_RATIO -
                                        1)//PRE_TRAIN_RATIO,
                            max_epoch_inc=0,
                            max_dsets=MAX_DSETS*PRE_TRAIN_RATIO,
                            max_dset_inc=MAX_DSETS*PRE_TRAIN_RATIO,
                            )
    return model


def do_eval(model, id):
    model = torch.jit.script(model)
    model.eval()
    model.to(PROD_DEVICE)
    model = torch.jit.optimize_for_inference(model)

    print(f" ## Eval({id})", end='', flush=True)
    eval_mean, eval_std = eval_nn(EVAL_ROUNDS,
                                  model,
                                  nb_subeval=NB_SUBEVAL,
                                  device=PROD_DEVICE)
    print(f" {eval_mean*100:.4g}% (±{eval_std*100:.3g})  ", flush=True)

    print(f" ## Loss({id}) ", end='', flush=True)
    with Producer(window=WINDOW,
                  prod_rounds=PROD_ROUNDS,
                  gen_func=gengames_nn(model, PROD_DEVICE)) as datagen:
        eval = torch.empty((NB_SUBEVAL))
        for evid in range(NB_SUBEVAL):
            eval[evid] = test_loss(datagen(VALID_HANDS, VALID_HANDS, device=PROD_DEVICE),
                                   model)
    print(f": {torch.mean(eval):.3g} (±{torch.std(eval):.2g})", flush=True)
    return eval_mean


def main():
    print(f"DEVICE = {DEVICE}")
    print(f"TRAIN_HANDS = {TRAIN_HANDS}")
    print(f"VALID_HANDS = {VALID_HANDS}")
    print(f"EVAL_ROUNDS = {EVAL_ROUNDS}")
    print(f"NB_SUBEVAL = {NB_SUBEVAL}")
    print(f"BATCH_SIZE = {BATCH_SIZE}")
    print(f"LOSS_FN = {LOSS_FN}")
    print(f"LEARNING_RATE = {LEARNING_RATE}")
    print(f"MOMENTUM = {MOMENTUM}")
    print(f"MAX_EPOCHS = {MAX_EPOCHS}")
    print(f"MAX_EPOCH_INC = {MAX_EPOCH_INC}")
    print(f"MAX_DSETS = {MAX_DSETS}")
    print(f"MAX_DSET_INC = {MAX_DSET_INC}")
    print(f"NB_HYPER_EPOCHS = {NB_HYPER_EPOCHS}")
    print(f"REPLACE_PERIOD = {REPLACE_PERIOD}")
    print(f"PROD_ROUNDS = {PROD_ROUNDS}")
    print(f"WINDOW = {WINDOW}")
    summary(CoincheNN())

    print(f"\n\n # Initialization...\n")
    model = do_init()
    best_win_rate = do_eval(model, "pre")
    print()

    model_bis = None
    prod_model = model
    for hepoch in range(NB_HYPER_EPOCHS):
        with Producer(window=WINDOW,
                      prod_rounds=PROD_ROUNDS,
                      gen_func=gengames_nn(prod_model, PROD_DEVICE)) as datagen:

            print(f"\n\n # Hyper epoch {hepoch+1}...\n")

            print(f" ## Training", flush=True)
            model = do_train(datagen, model, save=f"{hepoch+1:0>2d}")

            if hepoch % REPLACE_PERIOD == REPLACE_PERIOD-1:
                print(f"\n ## Training (bis1)", flush=True)
                model_bis = do_train(datagen,
                                     do_init(pre_train=False),
                                     save=f"modelbis-{hepoch+1:0>2d}-1")
                print(f"\n ## Training (bis2)", flush=True)
                model_bis = do_train(datagen,
                                     model_bis,
                                     save=f"modelbis-{hepoch+1:0>2d}-2")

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
