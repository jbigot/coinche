import gc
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
DEFAULT_NB_SUBEVAL = 1
DEFAULT_LOSS = torch.nn.MSELoss


def default_optimizer(p): return torch.optim.SGD(p, lr=1e-3)


def eval_nn(eval_size, model, *, device=DEVICE, nb_subeval=DEFAULT_NB_SUBEVAL, verbose=1):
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
    return torch.mean(eval).to("cpu").item(), torch.std(eval).to("cpu").item()


def test_loss(dataloader, model, *, loss_fn=None):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()

    num_batches = len(dataloader)
    model.eval()
    test_loss = 0
    with torch.no_grad():
        for X, y in dataloader:
            X, y = X.to(torch.float), y.to(torch.float)
            pred = model(X)
            test_loss += loss_fn(pred, y).item()
    return test_loss / num_batches


def epoch_train(dataloader, model, *, loss_fn=None, optimizer=None, verbose=1):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    model.train()

    start_time = datetime.now()

    for batch_id, (input, expect) in enumerate(dataloader):
        iter_time = datetime.now()
        input = input.to(torch.float)
        expect = expect.to(torch.float)

        move_time = datetime.now()

        pred = model(input)

        pred_time = datetime.now()

        if torch.any(torch.isnan(pred)) and verbose > 0:
            print("!!! batch {batch_id+1}/{len(dataloader)}: "
                  "NAN detected in pred !!!", flush=True)
            return model

        nanpred_time = datetime.now()

        loss = loss_fn(pred, expect)

        loss_time = datetime.now()

        if torch.any(torch.isnan(loss)) and verbose > 0:
            print("!!! batch {batch_id+1}/{len(dataloader)}: "
                  "NAN detected in loss !!!", flush=True)
            return model

        nanloss_time = datetime.now()

        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        optimizer.step()

        optim_time = datetime.now()

        if verbose > 0:
            to_print = (
                (100*(batch_id+1))//len(dataloader)
                -
                (100*(batch_id))//len(dataloader)
            )
            if verbose == 1:
                print("."*to_print, end='', flush=True)
            elif verbose == 2 and to_print > 0:
                print(
                    f"move_time = {(move_time-iter_time).total_seconds():.2g}s")
                print(
                    f"pred_time = {(pred_time-move_time).total_seconds():.2g}s")
                print(
                    f"nanpred_time = {(nanpred_time-pred_time).total_seconds():.2g}s")
                print(
                    f"loss_time = {(loss_time-nanpred_time).total_seconds():.2g}s")
                print(
                    f"nanloss_time = {(nanloss_time-loss_time).total_seconds():.2g}s")
                print(
                    f"optim_time = {(optim_time-nanloss_time).total_seconds():.2g}s")
                bandwidth = (
                    (batch_id+1)*input.shape[0])/(optim_time-start_time).total_seconds()
                print(f"batch {batch_id+1}/{len(dataloader)}: "
                      f"loss={loss} ({ufmt(bandwidth)}h/s)",
                      flush=True)

    return model


def dset_train(train_data,
               test_data,
               model,
               *,
               loss_fn=None,
               optimizer=None,
               max_epochs=DEFAULT_MAX_EPOCHS,
               max_epoch_inc=DEFAULT_MAX_EPOCH_INCREASE,
               ):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    best_loss = test_loss(test_data, model, loss_fn=loss_fn)
    num_inc = 0
    for epoch in range(max_epochs):
        print(f"\n E{epoch+1:<3d} ", end='', flush=True)
        model = epoch_train(train_data,
                            model,
                            loss_fn=loss_fn,
                            optimizer=optimizer)
        new_loss = test_loss(test_data, model, loss_fn=loss_fn)
        loss_change = (new_loss-best_loss)*100/best_loss
        if new_loss < best_loss:
            print(
                f" (\033[92m{loss_change:>+8.2g}%\033[0m)", end='', flush=True)
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_epoch_inc:
            print(
                f" (\033[33m{loss_change:>+8.2g}%\033[0m)", end='', flush=True)
            num_inc = num_inc + 1
        else:
            print(
                f" (\033[31m{loss_change:>+8.2g}%\033[0m)", end='', flush=True)
            break
    return model


def full_train(datagen,
               model,
               *,
               loss_fn=None,
               optimizer=None,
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
               ):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    model = model.to(device)
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    if test_mb_size is None:
        test_mb_size = mb_size
    while test_mb_size > test_size:
        test_mb_size //= 2

    hypertest_data = datagen(test_size, test_mb_size, device=device)
    best_loss = test_loss(hypertest_data, model, loss_fn=loss_fn)
    print()
    num_inc = 0
    for dset_id in range(max_dsets):
        print(f"Dset {dset_id+1}   ", end='', flush=True)
        train_data = datagen(train_size, mb_size, device=device)
        test_data = datagen(test_size, test_mb_size, device=device)
        model = dset_train(train_data,
                           test_data,
                           model,
                           loss_fn=loss_fn,
                           optimizer=optimizer,
                           max_epochs=max_epochs,
                           max_epoch_inc=max_epoch_inc,
                           )

        del train_data
        del test_data
        gc.collect()
        if torch.cuda.is_available():
            torch.cuda.empty_cache()

        if save is not None:
            torch.save(model.state_dict(), f"{save}-{dset_id:0>3d}.pth")

        new_loss = test_loss(hypertest_data, model, loss_fn=loss_fn)
        print(" => ", end='')
        loss_change = (new_loss-best_loss)*100/best_loss
        if new_loss < best_loss:
            print(f"\033[92m{loss_change:>+.2g}% :)\033[0m", flush=True)
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_dset_inc:
            num_inc = num_inc + 1
            print(
                f"\033[33m{loss_change:>+.2g}% :|\033[0m ({num_inc})", flush=True)
        else:
            print(
                f"\033[31m{loss_change:>+.2g}% :(\033[0m ok, done!", flush=True)
            break

    return model
