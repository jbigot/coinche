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
from queue import Queue, Full
from threading import Thread
from torch import nn
from torch.utils.data import ChainDataset, DataLoader, Dataset, TensorDataset
from pycoinche import gengames


# Get cpu or gpu device for training.
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)

# parameters
TEST_BATCHES = 4096
TEST_BATCH_SIZE = 512
MAX_EPOCHS = 1000
MAX_INC = 10
LAYER_SIZES = [128, 512, 2048, 8192]
BATCH_SIZES = [64, 256, 1024, 4096]
TRAIN_BATCHES = [65536]
BEST_OF = 3

NB_CARDS = 32
NB_CARDSETS = 9
NB_TEAMS = 2
NB_PROD_ROUNDS = 65536


class TupleDataset(Dataset):

    def __init__(self, *dsets):
        assert(all([len(e) == len(dsets[0]) for e in dsets]))
        self.dsets = dsets

    def __len__(self):
        return len(self.dsets[0])

    def __getitem__(self, key):
        return tuple(e[key] for e in self.dsets)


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

    def __init__(self, window=2):
        self._stop = False
        self.queue = Queue(window-1)

        self.pin_memory = True if torch.cuda.is_available() else False

        self._states = torch.zeros(
            (0, NB_CARDSETS, NB_CARDS), pin_memory=self.pin_memory)
        self._expectations = torch.empty(
            (0, NB_TEAMS), pin_memory=self.pin_memory)

        self._producer = Thread(target=self._produce)
        self._producer.start()

    def _produce(self):
        while(not self._stop):
            states = torch.zeros(
                (NB_PROD_ROUNDS, NB_CARDS, NB_CARDSETS, NB_CARDS), pin_memory=self.pin_memory)
            expectations = torch.empty(
                (NB_PROD_ROUNDS, NB_CARDS, NB_TEAMS), pin_memory=self.pin_memory)

            gengames(states, expectations)

            states = states.view(
                states.shape[0]*states.shape[1], states.shape[2], states.shape[3])
            expectations = expectations.view(
                expectations.shape[0]*expectations.shape[1], expectations.shape[2])

            needput = True
            while needput:
                try:
                    self.queue.put(
                        (states.to(DEVICE), expectations.to(DEVICE)), timeout=1)
                    needput = False
                except Full:
                    pass

    def __call__(self, size):
        consumed = 0
        states = []
        expectations = []
        while consumed < size:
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
        if self._producer is not None and wait:
            while self._producer.is_alive():
                self._producer.join(timeout=1)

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


def load_model(path):
    path = Path(path)
    model = DroppingNN()
    if path.is_file():
        model.load_state_dict(torch.load(path, map_location=DEVICE))
    model = model.to(DEVICE)
    return model


def optim(model, datagen, batch_size, train_batches):
    model = model.to(DEVICE)

    # optimizer
    loss_fn = nn.MSELoss()
    optimizer = torch.optim.SGD(model.parameters(), lr=1e-3)

    # Optimization loop
    test_loader = DataLoader(datagen(train_batches//16), batch_size)
    best_loss = test(loss_fn, model, test_loader)
    num_inc = 0
    for t in range(MAX_EPOCHS):
        print(f"Epoch {t+1:<4} ", end='')
        loss = math.inf
        while True:
            ckpt = deepcopy(model.state_dict())
            train(loss_fn, optimizer, model, DataLoader(
                datagen(train_batches), batch_size))
            new_loss = test(loss_fn, model, test_loader)
            if new_loss < loss:
                loss = new_loss
            else:
                model.load_state_dict(ckpt)
                break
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

        # model
        model = load_model("model.pth")

        # data
        print("Loading test data...")
        datagen = Producer()
        test_loader = DataLoader(datagen(TEST_BATCHES), TEST_BATCH_SIZE)

        # optimizer
        loss_fn = nn.MSELoss()
        optimizer = torch.optim.SGD(model.parameters(), lr=1e-3)

        # Optimization loop
        best_loss = math.inf
        best_params = math.inf
        all_losses = torch.full((len(LAYER_SIZES), len(LAYER_SIZES), len(
            BATCH_SIZES), len(TRAIN_BATCHES)), math.inf)
        all_params = {}
        for l1s_id, l1s in enumerate(LAYER_SIZES):
            for l2s_id, l2s in enumerate(LAYER_SIZES):
                for batch_size_id, batch_size in enumerate(BATCH_SIZES):
                    for train_batches_id, train_batches in enumerate(TRAIN_BATCHES):
                        best_p_loss = math.inf
                        best_p_params = None
                        for retry in range(BEST_OF):
                            model = optim(DroppingNN(l1s, l2s), datagen,
                                          batch_size, train_batches)
                            loss = test(loss_fn, model, test_loader)
                            if loss < best_p_loss:
                                best_p_loss = loss
                                best_p_params = model.state_dict()
                        all_losses[l1s_id, l2s_id, batch_size_id,
                                   train_batches_id] = best_p_loss
                        all_params[(l1s_id, l2s_id, batch_size_id,
                                    train_batches_id)] = best_p_params
                        print(
                            f"DroppingNN({l1s}, {l2s}), {batch_size}, {train_batches}"
                            f" => {best_p_loss}")
                        if best_p_loss < best_loss:
                            best_loss = best_p_loss
                            best_params = (l1s, l2s, batch_size, train_batches)
                            print(f"New best! {best_params}: {best_loss}")
                        else:
                            print(f"Current best {best_params}: {best_loss}")

        print(f"Finished, best params: {best_params}: {best_loss}")
        datagen.stop(wait=False)
        torch.save(all_losses, 'losses.pt')
        torch.save(all_losses, 'params.pt')
        datagen.stop()
    except BaseException:
        datagen.stop()


if __name__ == '__main__':
    main()
