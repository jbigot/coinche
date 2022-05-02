#!/usr/bin/env python3

import sys
import torch
import torch.jit
from collections import OrderedDict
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

    def __init__(self):
        super(DroppingNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Dropout(p=.1),
            nn.Linear(9*32, 2048),
            nn.ReLU(),
            nn.Dropout(p=.2),
            nn.Linear(2048, 2048),
            nn.ReLU(),
            nn.Dropout(p=.3),
            nn.Linear(2048, 2),
            nn.Flatten(),
        )

    def load_state_dict(self, state_dict):
        if 'linear_relu_stack.0.weight' in state_dict:
            state_dict = OrderedDict([
                ('stack.2.weight', state_dict['linear_relu_stack.0.weight']),
                ('stack.2.bias', state_dict['linear_relu_stack.0.bias']),
                ('stack.5.weight', state_dict['linear_relu_stack.2.weight']),
                ('stack.5.bias', state_dict['linear_relu_stack.2.bias']),
                ('stack.8.weight', state_dict['linear_relu_stack.4.weight']),
                ('stack.8.bias', state_dict['linear_relu_stack.4.bias']),
            ])
        super(DroppingNN, self).load_state_dict(state_dict)

    def forward(self, x):
        return self.stack(x)


torch.autograd.set_detect_anomaly(True)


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
                  f" {current/dur:.0f}e/s => {dur}s", flush=True)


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
    training = torch.jit.load("training-couples.pt")
    print(repr(training))
    print(training)
    training_data = CustomDataset(
        training._parameters['0'],
        training._parameters['1'])
    del training
    testing = torch.jit.load("testing-couples.pt")
    test_data = CustomDataset(
        testing._parameters['0'],
        testing._parameters['1'])
    print(f"Using batch size = {batch_size}")
    test_dataloader = DataLoader(test_data, batch_size=batch_size)
    train_dataloader = DataLoader(training_data, batch_size=batch_size)
    return test_dataloader, train_dataloader


def load_model():
    model = DroppingNN()
    if Path("model.pth").is_file():
        print("Loading model from disk")
        model.load_state_dict(torch.load(
            "model.pth", map_location=torch.device(device)))
    model = model.to(device)
    print(model)
    return model


# get batch_size from command line
batch_size = 512
if len(sys.argv) > 1:
    batch_size = int(sys.argv[1])
print(f"Using batch size = {batch_size}")

# Get cpu or gpu device for training.
device = "cuda" if torch.cuda.is_available() else "cpu"
print(f"Using {device} device")

# Load model
model = load_model()

# Load data
test_dataloader, train_dataloader = load_dsets(batch_size)

# Create optimizer
loss_fn = nn.MSELoss()
optimizer = torch.optim.SGD(model.parameters(), lr=1e-3)

# Optimization loop
max_epochs = 256
t_start = 0
loss_e = torch.empty(max_epochs+10)
for t in range(max_epochs):
    print(f"Epoch {t+1}\n-------------------------------", flush=True)
    train(train_dataloader, model, loss_fn, optimizer)
    loss_e[t] = test(test_dataloader, model, loss_fn)
    if t - t_start > 0 and loss_e[t] > loss_e[t-1]:
        if t == t_start + 1 and t_start > 0:
            break
        print("Reloading model & data!")
        model = load_model()
        test_dataloader, train_dataloader = load_dsets(batch_size)
        t_start = t+1
        print(flush=True)
    else:
        torch.save(model.state_dict(), "model.pth")

print("Done!")
