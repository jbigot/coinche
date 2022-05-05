#!/usr/bin/env python3

import itertools
import math
import statistics
import sys
import torch
import torch.jit
from copy import deepcopy
from collections import OrderedDict
from datetime import datetime
from pathlib import Path
from pycoinche import gengames
from queue import Queue, Full
from random import shuffle
from threading import Thread
from torch import nn
from torch.utils.data import ChainDataset, DataLoader, Dataset, TensorDataset


# Get cpu or gpu device for training.
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)

# parameters
NB_PROD_ROUNDS = 65536
TEST_SIZE = 65536
TEST_MB_SIZE = 4096
MAX_EPOCHS = 100
MAX_INC = 25

# constants
NB_CARDS = 32
NB_CARDSETS = 9
NB_TEAMS = 2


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


class Producer:

    WINDOW_SIZE = 3

    def __init__(self, window=None):
        if window is None:
            window = self.WINDOW_SIZE
        self._stop = False
        self._exception = None

        self.queue = Queue(window-1)

        self.pin_memory = True if torch.cuda.is_available() else False

        self._states = torch.zeros(
            (0, NB_CARDSETS, NB_CARDS), pin_memory=self.pin_memory)
        self._expectations = torch.empty(
            (0, NB_TEAMS), pin_memory=self.pin_memory)

        self._producer = Thread(target=self._produce)
        self._producer.start()

    def _produce(self):
        try:
            while not self._stop:
                states = torch.zeros(
                    (NB_PROD_ROUNDS, NB_CARDS, NB_CARDSETS, NB_CARDS), pin_memory=self.pin_memory)
                expectations = torch.empty(
                    (NB_PROD_ROUNDS, NB_CARDS, NB_TEAMS), pin_memory=self.pin_memory)

                gengames(states, expectations)

                states = states.view(
                    states.shape[0]*states.shape[1], states.shape[2], states.shape[3]).to(DEVICE)
                expectations = expectations.view(
                    expectations.shape[0]*expectations.shape[1], expectations.shape[2]).to(DEVICE)

                data = (states, expectations)
                while data is not None:
                    if self._stop:
                        break
                    try:
                        self.queue.put(data, timeout=1)
                        data = None
                    except Full:
                        pass
        except BaseException as e:
            self._exception = e
            self._stop = True

    def __call__(self, size):
        consumed = 0
        states = []
        expectations = []
        while consumed < size:
            if self._exception is not None:
                raise self._exception
            if self._states.shape[0] == 0:
                self._states,  self._expectations = self.queue.get()
            consumable = min(self._states.shape[0], size-consumed)
            states.append(self._states[:consumable])
            self._states = self._states[consumable:]
            expectations.append(self._expectations[:consumable])
            self._expectations = self._expectations[consumable:]
            return TensorDataset(torch.cat(states), torch.cat(expectations))

    def stop(self, wait=True):
        self._stop = True
        while not self.queue.empty():
            self.queue.get_nowait()
        while wait and self._producer is not None and self._producer.is_alive():
            while not self.queue.empty():
                self.queue.get_nowait()
            self._producer.join(timeout=1)
            if self._exception is not None:
                raise self._exception

    def __del__(self):
        self.stop()


def train(loss_fn, optimizer, model, dataloader):
    model.train()
    print_period = (len(dataloader) // 100)+1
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


def optim(datagen, model, mb_size, data_size):
    model = model.to(DEVICE)

    # optimizer
    loss_fn = nn.MSELoss()
    optimizer = torch.optim.SGD(model.parameters(), lr=1e-3)

    # Optimization loop
    test_loader = DataLoader(datagen(TEST_SIZE),
                             TEST_MB_SIZE, drop_last=True)
    best_loss = test(loss_fn, model, test_loader)
    num_inc = 0
    for t in range(MAX_EPOCHS):
        print(f"Epoch {t+1:<4} ", end='')
        loss = math.inf
        train(loss_fn, optimizer, model,
              DataLoader(datagen(data_size), mb_size, drop_last=True))
        loss = test(loss_fn, model, test_loader)
        print(f"      => loss: {loss:<5.4g} ", end='')
        if loss < best_loss:
            print(":)")
            best_loss = loss
            num_inc = 0
        else:
            num_inc = num_inc + 1
            if num_inc > MAX_INC:
                print(":| ok, done!")
                break
            print(f":| ({num_inc})")
    return model
