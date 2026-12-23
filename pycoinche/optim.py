'''Training and evaluating networks.

The evaluations script the model and run games with it in the C++ engine (_cxx).
'''
import gc
import math
import numpy as np
import time
from copy import deepcopy
from datetime import datetime

import torch

from . import _cxx
from .common import ufmt

# Get cpu or gpu device for training.
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)

# parameters
DEFAULT_TRAIN_SIZE = 1024*1024
DEFAULT_MB_SIZE = 1024
DEFAULT_TEST_SIZE = 65536
DEFAULT_TST_MB_SIZE = 1024
DEFAULT_MAX_EPOCHS = 10
DEFAULT_MAX_EPOCH_INCREASE = 0
DEFAULT_MAX_DSETS = 10
DEFAULT_MAX_DSET_INCREASE = 0
DEFAULT_LOSS = torch.nn.MSELoss


def default_optimizer_fn(p): return torch.optim.SGD(p, lr=1e-3)


def eval_nn(eval_size, model, *, device=DEVICE, nb_subeval=1, verbose=1):
    '''Fraction of rounds won by a pair playing with model against a pair of random players

    nb_subeval runs of eval_size rounds each; returns their mean and standard deviation.
    '''
    model = torch.jit.script(deepcopy(model))
    model.eval()
    model.to(device)
    model = torch.jit.optimize_for_inference(model)
    model = model._c

    eval = torch.empty((nb_subeval))
    for evid in range(nb_subeval):
        eval[evid] = _cxx.eval_nn(eval_size, model, device)
        if verbose > 0:
            print(".", end='', flush=True)
    return torch.mean(eval).item(), torch.std(eval).item()


def eval_vs(eval_size, model1, model2, *, device=DEVICE, nb_subeval=1, verbose=1):
    '''Fraction of rounds won by a pair playing with model1 against a pair playing with model2

    nb_subeval runs of eval_size rounds each; returns their mean and standard deviation.
    '''
    model1 = torch.jit.script(deepcopy(model1))
    model1.eval()
    model1.to(device)
    model1 = torch.jit.optimize_for_inference(model1)
    model1 = model1._c

    model2 = torch.jit.script(deepcopy(model2))
    model2.eval()
    model2.to(device)
    model2 = torch.jit.optimize_for_inference(model2)
    model2 = model2._c

    eval = torch.empty((nb_subeval))
    for evid in range(nb_subeval):
        eval[evid] = _cxx.eval_vs(eval_size, model1, model2, device)
        if verbose > 0:
            print(".", end='', flush=True)
    return torch.mean(eval).item(), torch.std(eval).item()


def test_loss(dataloader, model, *, loss_fn=None):
    '''Mean loss of model over the batches of dataloader; inf if it diverged'''
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()

    num_batches = len(dataloader)
    model.eval()
    loss = 0
    with torch.no_grad():
        for input, expect in dataloader:
            input, expect = input.to(torch.float), expect.to(torch.float)
            pred = model(input)
            loss = loss + loss_fn(pred, expect).item()
            if np.isnan(loss) or np.isinf(loss):
                return math.inf
    return loss / num_batches


def epoch_train(dataloader,
                model,
                *,
                loss_fn=None,
                optimizer=None,
                verbose=2,
                clip=None,
                writer=None
                ):
    '''One pass of model over dataloader; clip bounds the gradient norm; returns model'''
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    if optimizer is None:
        optimizer = default_optimizer_fn(model.parameters())

    model.train()
    start_time = datetime.now()
    print_time = start_time
    hands = 0
    cum_loss = 0
    for batch_id, (input, expect) in enumerate(dataloader):

        optimizer.zero_grad()
        pred = model(input.to(torch.float))
        loss = loss_fn(pred, expect.to(torch.float))
        loss.backward()
        if clip is not None:
            torch.nn.utils.clip_grad_norm_(model.parameters(), clip)
        optimizer.step()

        if writer is not None:
            writer.add_scalar('Train/loss', loss, batch_id)
            duration = (datetime.now()-print_time).total_seconds()
            hands += input.shape[0]
            if duration > 10:
                print(f"batch {batch_id}/{len(dataloader)}: {ufmt(hands/duration)}h/s",
                      flush=True)
                print_time = datetime.now()
                hands = 0
        if verbose > 0:
            duration = (datetime.now()-start_time).total_seconds()
            to_print = (
                (100*(batch_id+1))//len(dataloader)
                -
                (100*(batch_id))//len(dataloader)
            )
            if verbose == 1:
                print("."*to_print, end='')
            if verbose == 2:
                print("."*to_print, end='', flush=True)
            elif verbose == 3 and to_print > 0:
                hands = (batch_id+1)*input.shape[0]
                tot_hands = len(dataloader)*input.shape[0]
                bandwidth = hands/duration
                print(f"batch {batch_id+1}/{len(dataloader)}, "
                      f"hands {ufmt(hands)}/{ufmt(tot_hands)}: "
                      f"loss={loss:.5g} ({ufmt(bandwidth)}h/s)",
                      flush=True)

    return model


def dset_train(train_data,
               valid_data,
               model,
               *,
               loss_fn=None,
               optimizer=None,
               max_epochs=DEFAULT_MAX_EPOCHS,
               max_epoch_inc=DEFAULT_MAX_EPOCH_INCREASE,
               out_nb_epoch=False,
               verbose=1,
               clip=None,
               writer=None,
               ):
    '''Trains model on train_data with early stopping, returns it (and the epoch count when
    out_nb_epoch)

    Runs up to max_epochs epochs; after max_epoch_inc epochs in a row that fail to improve the
    loss on valid_data, stops at the next one that does not either.
    '''
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    if optimizer is None:
        optimizer = default_optimizer_fn(model.parameters())

    best_loss = test_loss(valid_data, model, loss_fn=loss_fn)
    if writer is not None:
        writer.add_scalar('Dset/loss', best_loss, 0)
    num_inc = 0
    for epoch in range(1, max_epochs+1):
        epoch_time = datetime.now()
        if verbose > 0:
            print(f"\n E{epoch:<3d} ", end='', flush=True)
        print(f"Epoch {epoch:<3d} ", flush=True)
        model = epoch_train(
            train_data,
            model,
            loss_fn=loss_fn,
            optimizer=optimizer,
            verbose=verbose,
            clip=clip,
            writer=writer,
        )
        new_loss = test_loss(valid_data, model, loss_fn=loss_fn)
        if writer is not None:
            writer.add_scalar('Dset/loss', new_loss, epoch)
            duration = (datetime.now()-epoch_time).total_seconds()
            print(f"Epoch duration: {duration:.3g}s", end='')
        loss_change = (new_loss-best_loss)*100/best_loss
        stop = False
        if new_loss < best_loss:
            color = 92
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_epoch_inc:
            color = 33
            num_inc = num_inc + 1
        else:
            color = 31
            stop = True
        if verbose > 0:
            print(
                f" (\033[{color}m{loss_change:>+8.2g}%\033[0m, {new_loss:.4g})", end='')
        if stop:
            break
    if out_nb_epoch:
        return model, epoch+1
    return model


def full_train(datagen,
               model,
               *,
               loss_fn=None,
               optimizer_fn=default_optimizer_fn,
               train_size=DEFAULT_TRAIN_SIZE,
               mb_size=DEFAULT_MB_SIZE,
               test_size=DEFAULT_TEST_SIZE,
               test_mb_size=None,
               max_dsets=DEFAULT_MAX_DSETS,
               max_dset_inc=DEFAULT_MAX_DSET_INCREASE,
               max_epochs=DEFAULT_MAX_EPOCHS,
               max_epoch_inc=DEFAULT_MAX_EPOCH_INCREASE,
               device=DEVICE,
               save=None,
               verbose=1,
               ):
    '''Trains model on successive fresh datasets from datagen (a Producer), with early stopping

    Each dataset is trained on with dset_train; stops after max_dset_inc datasets in a row that
    fail to improve the loss on a fixed test set. With save, stores the weights after each.
    '''
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    model = model.to(device)

    if test_mb_size is None:
        test_mb_size = mb_size
    while test_mb_size > test_size:
        test_mb_size //= 2

    hypertest_data = datagen(test_size, test_mb_size, device=device)
    print(flush=True)
    best_loss = test_loss(hypertest_data, model, loss_fn=loss_fn)
    num_inc = 0
    nepoch = max_epochs+1
    for dset_id in range(max_dsets):
        print(f"Dset {dset_id+1}   ", end='', flush=True)
        train_data = datagen(train_size, mb_size, device=device)
        test_data = datagen(test_size, test_mb_size, device=device)
        optimizer = optimizer_fn(model.parameters())
        model, nepoch = dset_train(
            train_data,
            test_data,
            model,
            loss_fn=loss_fn,
            optimizer=optimizer,
            max_epochs=max_epochs,
            max_epoch_inc=max_epoch_inc,
            out_nb_epoch=True,
            verbose=verbose,
        )

        del train_data
        del test_data
        gc.collect()
        time.sleep(1e-5)

        if torch.cuda.is_available():
            torch.cuda.empty_cache()

        if save is not None:
            torch.save(model.state_dict(), f"{save}-{dset_id:0>3d}.pth")

        new_loss = test_loss(hypertest_data, model, loss_fn=loss_fn)
        print(" => ", end='')
        loss_change = (new_loss-best_loss)*100/best_loss
        if new_loss < best_loss:
            print(
                f"\033[92m{loss_change:>+.2g}%, {new_loss:.4g} :)\033[0m", flush=True)
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_dset_inc:
            num_inc = num_inc + 1
            print(
                f"\033[33m{loss_change:>+.2g}%, {new_loss:.4g} :|\033[0m ({num_inc})", flush=True)
        else:
            print(
                f"\033[31m{loss_change:>+.2g}%, {new_loss:.4g} :(\033[0m ok, done!", flush=True)
            break

    return model
