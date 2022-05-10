#!/usr/bin/env python3

import atexit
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
DEFAULT_MB_SIZE = 1024
DEFAULT_TEST_SIZE = 65536
DEFAULT_MAX_EPOCHS = 100
DEFAULT_MAX_SUB_EPOCHS = 10
DEFAULT_MAX_INC = 25


class DroppingNN(nn.Module):

    def __init__(self, l1s=2048, l2s=2048):
        super(DroppingNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Dropout(p=.1),
            nn.Linear(9*32, l1s),
            nn.ReLU(),
            nn.Dropout(p=.2),
            nn.Linear(l1s, l2s),
            nn.ReLU(),
            nn.Dropout(p=.3),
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
        # atexit.register(self.stop)

    def _get(self):
        while True:
            self._producer.health_check()
            try:
                states, expectations = self._queue.get(timeout=1)
                states = states.to(DEVICE)
                expectations = expectations.to(DEVICE)
                return states, expectations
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
        return TensorDataset(torch.cat(states), torch.cat(expectations))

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


def train(dataloader, model, loss_fn, optimizer):
    model.train()
    print_period = max((99+len(dataloader)) // 100, 1)
    for batch_id, (X, y) in enumerate(dataloader):
        X, y = X.to(DEVICE), y.to(DEVICE)

        pred = model(X)
        loss = loss_fn(pred, y)

        optimizer.zero_grad()
        loss.backward()
        optimizer.step()

        if batch_id % print_period == print_period-1:
            print(".", end='', flush=True)


@torch.no_grad()
def test(loss_fn, model, dataloader):
    num_batches = len(dataloader)
    model.eval()
    test_loss = 0
    for X, y in dataloader:
        X, y = X.to(DEVICE), y.to(DEVICE)
        pred = model(X)
        test_loss += loss_fn(pred, y).item()
    return test_loss / num_batches


def eval_nn(eval_size, model):
    eval = torch.empty((10))
    for evid in range(10):
        eval[evid] = _cxx.eval_nn(
            eval_size, torch.jit.script(model)._c, DEVICE)
        print(".", end='', flush=True)
    return torch.mean(eval), torch.std(eval)


def optim(datagen,
          model,
          train_size,
          *,
          mb_size=DEFAULT_MB_SIZE,
          max_epoch=DEFAULT_MAX_EPOCHS,
          max_inc=DEFAULT_MAX_INC,
          test_size=DEFAULT_TEST_SIZE,
          max_sub_epoch=DEFAULT_MAX_SUB_EPOCHS,
          loss_fn=None):
    model = model.to(DEVICE)

    test_mb_size = mb_size
    while test_size < 2*test_mb_size:
        test_mb_size //= 2

    # optimizer
    loss_fn = nn.MSELoss() if loss_fn is None else loss_fn
    optimizer = torch.optim.SGD(model.parameters(), lr=1e-3)

    # Optimization loop
    testld = DataLoader(datagen(test_size), test_mb_size, drop_last=True)
    best_loss = math.inf
    num_inc = 0
    for t in range(max_epoch):
        print(f"Epoch {t+1:<4} ", end='', flush=True)
        loss = math.inf
        se_data = DataLoader(datagen(train_size), mb_size, drop_last=True)
        se_test = DataLoader(datagen(test_size), test_mb_size, drop_last=True)
        for sub_epoch in range(max_sub_epoch):
            train(se_data, model, loss_fn, optimizer)
            new_loss = test(loss_fn, model, se_test)
            print(f" ({new_loss:<5.4g})", end='', flush=True)
            if new_loss < loss and sub_epoch < max_sub_epoch-1:
                loss = new_loss
                print(f"\n           ", end='')
            else:
                break
        loss = test(loss_fn, model, testld)
        print(f"  => loss: {loss:<5.4g} ", end='')
        if loss < best_loss:
            print(":)", flush=True)
            best_loss = loss
            num_inc = 0
        else:
            num_inc = num_inc + 1
            if num_inc > max_inc:
                print(":| ok, done!", flush=True)
                break
            print(f":| ({num_inc})", flush=True)
    gc.collect()
    if torch.cuda.is_available():
        torch.cuda.empty_cache()
    print("   ---", flush=True)
    return model
