#!/usr/bin/env python3

import itertools
import math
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
NB_PROD_ROUNDS = 16384
TEST_BATCHES = 16384
TEST_BATCH_SIZE = 4096
MAX_EPOCHS = 100
MAX_INC = 25
L1_SIZES = [64, 128, 256]
L2_SIZES = [2048, 4092, 8192]
BATCH_SIZES = [1024, 64]
BATCH_MULT = 8192
BEST_OF = 3
WINDOW_SIZE = 5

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

    def __init__(self, window=WINDOW_SIZE):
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


def test(loss_fn, model, dataloader):
    num_batches = len(dataloader)
    model.eval()
    test_loss = 0
    with torch.no_grad():
        for X, y in dataloader:
            X, y = X.to(DEVICE), y.to(DEVICE)
            pred = model(X)
            test_loss += loss_fn(pred, y).item()
    return test_loss / num_batches


def optim(model, datagen, batch_size, train_batches):
    model = model.to(DEVICE)

    # optimizer
    loss_fn = nn.MSELoss()
    optimizer = torch.optim.SGD(model.parameters(), lr=1e-3)

    # Optimization loop
    test_loader = DataLoader(datagen(train_batches//16), batch_size, drop_last=True)
    best_loss = test(loss_fn, model, test_loader)
    num_inc = 0
    for t in range(MAX_EPOCHS):
        print(f"Epoch {t+1:<4} ", end='')
        loss = math.inf
        train(loss_fn, optimizer, model,
              DataLoader(datagen(train_batches), batch_size, drop_last=True))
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


def main():
    try:
        print(f"Running on {DEVICE}")
        print(f"TEST_BATCHES = {TEST_BATCHES}")
        print(f"TEST_BATCH_SIZE = {TEST_BATCH_SIZE}")
        print(f"MAX_EPOCHS = {MAX_EPOCHS}")
        print(f"MAX_INC = {MAX_INC}")
        print(f"L1_SIZES = {L1_SIZES}")
        print(f"L2_SIZES = {L2_SIZES}")
        print(f"BATCH_SIZES = {BATCH_SIZES}")
        print(f"NUM_BATCHES = {NUM_BATCHES}")
        print(f"BEST_OF = {BEST_OF}")
        print(f"NB_PROD_ROUNDS = {NB_PROD_ROUNDS}")
        print(f"WINDOW_SIZE = {WINDOW_SIZE}")
        print(flush=True)

        # data
        print("Loading test data...", flush=True)
        datagen = Producer(WINDOW_SIZE)
        test_loader = DataLoader(datagen(TEST_BATCHES), TEST_BATCH_SIZE, drop_last=True)

        # Optimization loop
        best_loss = math.inf
        best_params = ""
        all_losses = torch.full(
            (len(BATCH_SIZES), len(L1_SIZES), len(L2_SIZES)), math.inf)
        hyper_params = list(itertools.product(
            enumerate(BATCH_SIZES), enumerate(L1_SIZES), enumerate(L2_SIZES)))
        shuffle(hyper_params)
        for (batch_size_id, batch_size), (l1s_id, l1s), (l2s_id, l2s) in hyper_params:
            train_batches = int(BATCH_MULT * math.sqrt(batch_size))
            loss = []
            for retry in range(BEST_OF):
                print(f"DroppingNN({l1s}, {l2s}), {batch_size}: try {retry+1}/{BEST_OF}", flush=True)
                model = optim(DroppingNN(l1s, l2s), datagen, batch_size, train_batches)
                loss.append(test(nn.MSELoss(), model, test_loader))
                print(f"DroppingNN({l1s}, {l2s}), {batch_size}: try {retry+1}/{BEST_OF}"
                      f" => {loss}", flush=True)
            loss = min(loss)
            all_losses[batch_size_id, l1s_id, l2s_id] = loss
            print(f"DroppingNN({l1s}, {l2s}), {batch_size} => {loss}", flush=True)
            if loss < best_loss:
                best_loss = loss
                best_params = f"DroppingNN({l1s}, {l2s}), {batch_size}"
                print(f"New best! {best_params}: {best_loss}")
            else:
                print(f"Current best {best_params}: {best_loss}")

        print(f"Finished, {best_params}: {best_loss}", flush=True)
        datagen.stop(wait=False)
        torch.save(all_losses, 'losses.pt')
    except BaseException as e:
        print(e)
        raise e
    else:
        datagen.stop()


if __name__ == '__main__':
    main()
