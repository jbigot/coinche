#!/usr/bin/env python3

import sys
import torch
import torch.jit
from datetime import datetime
from pathlib import Path
from torch import nn
from torch.utils.data import DataLoader, Dataset


class CustomDataset(Dataset):
    def __init__(self, training_data, training_targets):
        self.training_data = training_data
        self.training_targets = training_targets
        print(f"Loaded training_data [N, T, F, C]: {self.training_data.shape}")
        print(
            f"Loaded training_targets [N, T, T]: {self.training_targets.shape}")
        self.training_targets = self.training_targets.view(
            self.training_targets.shape[0]*self.training_targets.shape[1],
            self.training_targets.shape[2])
        self.training_data = self.training_data.view(
            self.training_data.shape[0]*self.training_data.shape[1],
            self.training_data.shape[2],
            self.training_data.shape[3])
        print(f"Reshaped  training_data [N, F, C]: {self.training_data.shape}")
        print(
            f"Reshaped  training_targets [N, T]: {self.training_targets.shape}")

    def __len__(self):
        return self.training_data.shape[0]

    def __getitem__(self, idx):
        return self.training_data[idx], self.training_targets[idx]


class NeuralNetwork(nn.Module):

    def __init__(self):
        super(NeuralNetwork, self).__init__()
        self.flatten = nn.Flatten()
        self.linear_relu_stack = nn.Sequential(
            nn.Linear(9*32, 2048),
            nn.ReLU(),
            nn.Linear(2048, 2048),
            nn.ReLU(),
            nn.Linear(2048, 2)
        )

    def forward(self, x):
        x = self.flatten(x)
        logits = self.linear_relu_stack(x)
        return self.flatten(logits)


class DroppingNN(nn.Module):

    def __init__(self, onn=None):
        super(DroppingNN, self).__init__()
        f1 = nn.Flatten()
        d1 = nn.Dropout(p=.1, inplace=True)
        l1 = nn.Linear(9*32, 2048)
        r1 = nn.ReLU()
        d2 = nn.Dropout(p=.2, inplace=True)
        l2 = nn.Linear(2048, 2048)
        r2 = nn.ReLU()
        d3 = nn.Dropout(p=.3, inplace=True)
        l3 = nn.Linear(2048, 2)
        f2 = nn.Flatten()
        if onn is not None:
            print('onn.linear_relu_stack[0]', onn.linear_relu_stack[0])
            f1 = onn.flatten
            l1 = onn.linear_relu_stack[0]
            r1 = onn.linear_relu_stack[1]
            l2 = onn.linear_relu_stack[2]
            r2 = onn.linear_relu_stack[3]
            l3 = onn.linear_relu_stack[4]
            f2 = onn.flatten

        self.stack = nn.Sequential(
            f1,
            d1,
            l1,
            r1,
            d2,
            l2,
            r2,
            d3,
            l3,
            f2,
        )

    def forward(self, x):
        return self.stack(x)


def train(dataloader, model, loss_fn, optimizer):
    start = datetime.now()
    size = len(dataloader.dataset)
    model.train()
    out_freq = 500000 // len(next(iter(dataloader))[0])
    for batch, (X, y) in enumerate(dataloader):
        X, y = X.to(device), y.to(device)

        # Compute prediction error
        pred = model(X)
        loss = loss_fn(pred, y)

        # Backpropagation
        optimizer.zero_grad()
        loss.backward()
        optimizer.step()

        if (1+batch) % out_freq == 0 or batch == len(dataloader)-1:
            now = datetime.now()
            dur = (now - start).total_seconds()
            loss, current = loss.item(), (1+batch) * len(X)
            print(f"{now.time():%H:%M:%S} loss: {loss:>6.3f} [{current:>7d}/{size:>7d}]"
                  f" {current/dur:.0f}e/s => {dur}s")


def test(dataloader, model, loss_fn):
    size = len(dataloader.dataset)
    num_batches = len(dataloader)
    model.eval()
    test_loss, correct = 0, 0
    with torch.no_grad():
        for X, y in dataloader:
            X, y = X.to(device), y.to(device)
            pred = model(X)
            test_loss += loss_fn(pred, y).item()
            correct += (10 > abs(pred[:, 0] - y[:, 0])
                        ).type(torch.float).sum().item()
    test_loss /= num_batches
    correct /= size
    print(f"Test Error: \n Accuracy: {(100*correct):>0.1f}%, Avg loss: {test_loss:>8f} \n",
          flush=True)
    return test_loss


def load_dsets(batch_size):
    training_data = CustomDataset(
        torch.jit.load("training-data.pt")._parameters['0'],
        torch.jit.load("training-targets.pt")._parameters['0'])
    test_data = CustomDataset(
        torch.jit.load("testing-data.pt")._parameters['0'],
        torch.jit.load("testing-targets.pt")._parameters['0'])
    print(f"Using batch size = {batch_size}")
    test_dataloader = DataLoader(test_data, batch_size=batch_size)
    train_dataloader = DataLoader(training_data, batch_size=batch_size)
    return test_dataloader, train_dataloader


# Get cpu or gpu device for training.
device = "cuda" if torch.cuda.is_available() else "cpu"
print(f"Using {device} device")


model = DroppingNN()
if Path("model.pth").is_file():
    print("Loading from disk")
    try:
        model.load_state_dict(torch.load(
            "model.pth", map_location=torch.device(device)))
    except RuntimeError:
        model = NeuralNetwork()
        model.load_state_dict(torch.load(
            "model.pth", map_location=torch.device(device)))
        model = DroppingNN(model)

model = model.to(device)
print(model)
# pmodel = torch.nn.DataParallel(model) if device == "cuda" else model
pmodel = model


# Create data loaders.
batch_size = 512
if len(sys.argv) > 1:
    batch_size = int(sys.argv[1])
print(f"Using batch size = {batch_size}")
test_dataloader, train_dataloader = load_dsets(batch_size)


loss_fn = nn.L1Loss()
optimizer = torch.optim.SGD(pmodel.parameters(), lr=1e-3)


max_epochs = 256
loss_e = torch.empty(max_epochs+10)
for t in range(max_epochs):
    print(f"Epoch {t+1}\n-------------------------------")
    train(train_dataloader, pmodel, loss_fn, optimizer)
    loss_e[t] = test(test_dataloader, pmodel, loss_fn)
    if t > 0 and loss_e[t] > loss_e[t-1]:
        if t > 1 and loss_e[t] > loss_e[t-2]:
            break
        test_dataloader, train_dataloader = load_dsets(batch_size)
    torch.save(model.state_dict(), "model.pth")
print("Done!")
