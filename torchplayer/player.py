#!/usr/bin/env python3

import torch

from torch import nn
from torchvision import datasets


from torch.utils.data import DataLoader
from torchvision.transforms import ToTensor




training_data = torch.load("training-data.pt")
test_data = torch.load("training-targets.pt")
