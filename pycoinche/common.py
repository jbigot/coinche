#!/usr/bin/env python3

import gc
import math
import torch
from copy import deepcopy
from queue import Queue, Full, Empty
from threading import Thread
from torch import nn
from torch.utils.data import DataLoader, TensorDataset

from . import _cxx
from ._cxx import gengames, game_shape, result_shape, gengames_nn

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
DEFAULT_LOSS_FN = nn.MSELoss()


def default_optimizer(p): return torch.optim.SGD(p, lr=1e-3)


class DroppingNN(nn.Module):

    def __init__(self, l1s=2048, l2s=2048):
        super(DroppingNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(9*32, l1s),
            nn.ReLU(),
            nn.Dropout(p=.1),
            nn.Linear(l1s, l2s),
            nn.ReLU(),
            nn.Dropout(p=.1),
            nn.Linear(l2s, 2),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class ProducerThread(Thread):

    def __init__(self, queue, prod_rounds, gen_func):
        super(ProducerThread, self).__init__()

        self._gen_func = gen_func

        self._stop_requested = False
        self._exception = None

        self.prod_rounds = prod_rounds
        self._queue = queue

        self.pin_memory = True if torch.cuda.is_available() else False

    def run(self):
        try:
            gs = (self.prod_rounds,) + game_shape()
            rs = (self.prod_rounds,) + result_shape()
            while not self._stop_requested:
                states = torch.zeros(gs, pin_memory=self.pin_memory)
                expectations = torch.zeros(rs, pin_memory=self.pin_memory)

                self._gen_func(states, expectations)

                states = states.view(gs[0]*gs[1], *gs[2:])
                expectations = expectations.view(rs[0]*rs[1], *rs[2:])

                data = (states, expectations)
                while data is not None and not self._stop_requested:
                    try:
                        self._queue.put(data, timeout=1)
                        data = None
                    except Full:
                        gc.collect()
                        if torch.cuda.is_available():
                            torch.cuda.empty_cache()
                        pass
        except BaseException as e:
            gc.collect()
            if torch.cuda.is_available():
                torch.cuda.empty_cache()
            self._exception = e
            raise e

    def health_check(self):
        if self._exception is not None:
            raise self._exception
        if not self.is_alive():
            raise RuntimeError("dead thread")

    def stop(self, wait=True):
        self._stop_requested = True
        while not self._queue.empty():
            self._queue.get_nowait()
        gc.collect()
        while wait and self.is_alive():
            self.join(timeout=1)
            while not self._queue.empty():
                self._queue.get_nowait()


class Producer:

    DEFAULT_WINDOW_SIZE = 2
    DEFAULT_PROD_ROUNDS = 65536

    def __init__(self, window=None, prod_rounds=None, gen_func=None):
        if prod_rounds is None:
            prod_rounds = self.DEFAULT_PROD_ROUNDS
        if window is None:
            window = self.DEFAULT_WINDOW_SIZE
        if gen_func is None:
            gen_func = gengames

        self._queue = Queue(window)

        self._states = torch.zeros((0, ) + game_shape()[1:])
        self._expectations = torch.empty((0, ) + result_shape()[1:])

        self._producer = ProducerThread(self._queue, prod_rounds, gen_func)
        self._producer.start()

    def _get(self):
        while True:
            self._producer.health_check()
            try:
                return self._queue.get(timeout=1)
            except Empty:
                gc.collect()
                if torch.cuda.is_available():
                    torch.cuda.empty_cache()
                pass

    def __call__(self, size):
        self._producer.health_check()
        consumed = 0
        states = []
        expectations = []
        while consumed < size:
            if self._states.shape[0] == 0:
                self._producer.health_check()
                self._states, self._expectations = self._get()
            consumable = min(self._states.shape[0], size-consumed)
            states.append(self._states[:consumable])
            self._states = self._states[consumable:]
            expectations.append(self._expectations[:consumable])
            self._expectations = self._expectations[consumable:]
            consumed += consumable
        self._producer.health_check()
        states = torch.cat(states)
        expectations = torch.cat(expectations)
        return TensorDataset(states, expectations)

    def stop(self, wait=True):
        if self._producer is not None:
            self._producer.stop(wait)
            if wait:
                del self._producer
                self._producer = None

    def __del__(self):
        self.stop()

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.stop()


@torch.no_grad()
def test(dataloader, model, *, loss_fn=None, device=DEVICE):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS_FN

    model = model.to(device)

    num_batches = len(dataloader)
    model = model.to(device)
    model.eval()
    test_loss = 0
    for X, y in dataloader:
        X, y = X.to(device), y.to(device)
        pred = model(X)
        test_loss += loss_fn(pred, y).item()
    return test_loss / num_batches


def eval_nn(eval_size, model, device=DEVICE):
    model = model.to(device)
    eval = torch.empty((10))
    for evid in range(10):
        eval[evid] = _cxx.eval_nn(
            eval_size, torch.jit.script(model)._c, device)
        print(".", end='', flush=True)
    return torch.mean(eval), torch.std(eval)


def epoch_train(dataloader, model, *, loss_fn=None, optimizer=None, device=DEVICE):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS_FN
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    model = model.to(device)
    model.train()
    print_period = max((99+len(dataloader)) // 100, 1)

    for batch_id, (X, y) in enumerate(dataloader):
        X, y = X.to(device), y.to(device)

        pred = model(X)
        loss = loss_fn(pred, y)

        optimizer.zero_grad()
        loss.backward()
        optimizer.step()

        if batch_id % print_period == print_period-1:
            print(".", end='', flush=True)

    return model


def dset_train(train_data,
               test_data,
               model,
               *,
               dset_id=0,
               loss_fn=None,
               optimizer=None,
               max_epochs=DEFAULT_MAX_EPOCHS,
               max_epoch_inc=DEFAULT_MAX_EPOCH_INCREASE,
               device=DEVICE,
               ):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS_FN
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    best_loss = math.inf
    num_inc = 0
    for epoch in range(max_epochs):
        if epoch > 0:
            print(f"\n      E{epoch+1:<3d} ", end='', flush=True)
        else:
            print(f"Dset {dset_id+1:<5d} ", end='', flush=True)
        model = epoch_train(train_data,
                            model,
                            loss_fn=loss_fn,
                            optimizer=optimizer,
                            device=device)
        new_loss = test(test_data, model, loss_fn=loss_fn, device=device)
        if new_loss < best_loss:
            print(f"\033[92m ({new_loss:<5.4g})\033[0m", end='', flush=True)
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_epoch_inc:
            print(f"\033[33m ({new_loss:<5.4g})\033[0m", end='', flush=True)
            num_inc = num_inc + 1
        else:
            print(f"\033[31m ({new_loss:<5.4g})\033[0m", end='', flush=True)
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
               ):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS_FN
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    if test_mb_size is None:
        test_mb_size = mb_size
    while test_mb_size > test_size:
        test_mb_size //= 2

    hypertest_data = DataLoader(datagen(test_size),
                                test_mb_size,
                                drop_last=True)
    hypertest_data2 = DataLoader(datagen(test_size),
                                 test_mb_size,
                                 drop_last=True)
    hypertest_data3 = DataLoader(datagen(test_size),
                                 test_mb_size,
                                 drop_last=True)
    hypertest_data4 = DataLoader(datagen(test_size),
                                 test_mb_size,
                                 drop_last=True)
    best_loss = math.inf
    num_inc = 0
    for dset_id in range(max_dsets):
        train_data = DataLoader(datagen(train_size), mb_size, drop_last=True)
        test_data = DataLoader(datagen(test_size),
                               test_mb_size,
                               drop_last=True)
        model = dset_train(train_data,
                           test_data,
                           model,
                           loss_fn=loss_fn,
                           optimizer=optimizer,
                           max_epochs=max_epochs,
                           max_epoch_inc=max_epoch_inc,
                           dset_id=dset_id,
                           device=device)
        new_loss = test(hypertest_data, model, loss_fn=loss_fn, device=device)
        if new_loss < best_loss:
            print(f"\033[92m => {new_loss:<5.4g} :)\033[0m", flush=True)
            best_loss = new_loss
            new_loss = test(hypertest_data2, model,
                            loss_fn=loss_fn, device=device)
            print(f" {new_loss:<5.4g}", flush=True)
            new_loss = test(hypertest_data3, model,
                            loss_fn=loss_fn, device=device)
            print(f" {new_loss:<5.4g}", flush=True)
            new_loss = test(hypertest_data4, model,
                            loss_fn=loss_fn, device=device)
            print(f" {new_loss:<5.4g}", flush=True)
            num_inc = 0
        elif num_inc < max_dset_inc:
            print(
                f"\033[33m => {new_loss:<5.4g} :| ({num_inc})\033[0m", flush=True)
            num_inc = num_inc + 1
        else:
            print(
                f"\033[31m => {new_loss:<5.4g} :(\033[0m ok, done!", flush=True)
            break

    gc.collect()
    if torch.cuda.is_available():
        torch.cuda.empty_cache()

    return model
