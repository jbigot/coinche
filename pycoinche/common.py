#!/usr/bin/env python3

import torch

from gc import collect as gc_collect
from queue import Queue, Full, Empty
from threading import Thread
from torch import nn

from . import _cxx
from ._cxx import gengames

# Get cpu or gpu device for training.
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)

# parameters
DEFAULT_WINDOW_SIZE = 2
DEFAULT_PROD_ROUNDS = 64*1024
DEFAULT_TRAIN_SIZE = 1024*1024
DEFAULT_MB_SIZE = 1024
DEFAULT_TEST_SIZE = 65536
DEFAULT_TST_MB_SIZE = 1024
DEFAULT_MAX_EPOCHS = 10
DEFAULT_MAX_EPOCH_INCREASE = 0
DEFAULT_MAX_DSETS = 10
DEFAULT_MAX_DSET_INCREASE = 0
DEFAULT_NB_SUBEVAL = 1
DEFAULT_LOSS = nn.MSELoss


def default_optimizer(p): return torch.optim.SGD(p, lr=1e-3)


def gengames_nn(model, device=DEVICE):
    model = torch.jit.script(model)
    model.eval()
    model.to(device)
    model = torch.jit.optimize_for_inference(model)
    model = model._c

    def result(s, e):
        return _cxx.gengames_nn(s, e, model, device)
    return result


def eval_nn(eval_size, model, *, device=DEVICE, nb_subeval=DEFAULT_NB_SUBEVAL):
    model = torch.jit.script(model)
    model.eval()
    model.to(device)
    model = torch.jit.optimize_for_inference(model)
    model = model._c

    eval = torch.empty((nb_subeval))
    for evid in range(nb_subeval):
        eval[evid] = _cxx.eval_nn(eval_size, model, device)
        print(".", end='', flush=True)
    return torch.mean(eval), torch.std(eval)


def ufmt(num, binary=True):
    THSD = 1024.0 if binary else 1000.0
    YOTTA = "Yi" if binary else "Y"
    if binary:
        UNITS = ["", "ki", "Mi", "Gi", "Ti", "Pi", "Ei", "Zi"]
    else:
        UNITS = ["", "k", "M", "G", "T", "P", "E", "Z"]

    for unit in UNITS:
        if abs(num) < THSD:
            return f"{num:.3g}{unit}"
        num /= THSD
    return f"{num:.3g}{YOTTA}"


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


class CamiNN(nn.Module):

    def __init__(self):
        super(DroppingNN, self).__init__()
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(9*32, 256),
            nn.ReLU(),
            nn.Linear(256, 256),
            nn.ReLU(),
            nn.Linear(256, 256),
            nn.ReLU(),
            nn.Linear(256, 256),
            nn.ReLU(),
            nn.Linear(256, 2),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


class DeepNN(nn.Module):

    def __init__(self, *args, **kwargs):
        super(DeepNN, self).__init__(*args, **kwargs)
        self.stack = nn.Sequential(
            nn.Flatten(),
            nn.Linear(9*32, 256),
            nn.Sigmoid(),
            nn.Linear(256, 256),
            nn.Dropout(p=.1),
            nn.Sigmoid(),
            nn.Linear(256, 128),
            nn.Dropout(p=.08),
            nn.Sigmoid(),
            nn.Linear(128, 128),
            nn.Dropout(p=.06),
            nn.Sigmoid(),
            nn.Linear(128, 256),
            nn.Dropout(p=.05),
            nn.Sigmoid(),
            nn.Linear(256, 256),
            nn.Dropout(p=.03),
            nn.LeakyReLU(),
            nn.Linear(256, 2),
            nn.Flatten(),
        )

    def forward(self, x):
        return self.stack(x)


def suite_shuffle(input, expect, device=DEVICE):
    assert input.size(0) == expect.size(0), "Size mismatch between tensors"
    input = input.view(-1, 9, 4, 8)
    assert input.size(0) == expect.size(0), "Size mismatch between tensors"
    res_in = []
    SHUFS = [(1, 2, 3), (1, 3, 2), (2, 1, 3), (2, 3, 1), (3, 1, 2), (3, 2, 1)]
    for shuf in SHUFS:
        res_in.append(input[:, :, (0,)+shuf, :].view(-1, 9, 32))
    expect = expect[None, ...].expand(6, -1, -1).reshape(-1, 2)
    return torch.cat(res_in).to(device, non_blocking=True), expect.to(device, non_blocking=True)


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
            gs = (self.prod_rounds,) + _cxx.game_shape()
            rs = (self.prod_rounds,) + _cxx.result_shape()
            while not self._stop_requested:
                states = torch.zeros(
                    gs, pin_memory=self.pin_memory, dtype=torch.float32)
                expectations = torch.zeros(
                    rs, pin_memory=self.pin_memory, dtype=torch.float32)

                self._gen_func(states, expectations)

                states = states.view(gs[0]*gs[1], *gs[2:])
                expectations = expectations.view(rs[0]*rs[1], *rs[2:])

                data = (states, expectations)
                while data is not None and not self._stop_requested:
                    try:
                        self._queue.put(data, timeout=1)
                        data = None
                    except Full:
                        pass
        except BaseException as e:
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
        while wait and self.is_alive():
            self.join(timeout=1)
            while not self._queue.empty():
                self._queue.get_nowait()


class Producer:

    CURSOR = ['-', '\\', '|', '/']

    def __init__(self, window=None, prod_rounds=None, gen_func=None):
        if prod_rounds is None:
            prod_rounds = DEFAULT_PROD_ROUNDS
        if window is None:
            window = DEFAULT_WINDOW_SIZE
        if gen_func is None:
            gen_func = gengames

        self._queue = Queue(window)

        self._producer = ProducerThread(self._queue, prod_rounds, gen_func)
        self._producer.start()

    def _get(self, device=DEVICE):
        cursor = 0
        print(f'_', end='', flush=True)
        while True:
            self._producer.health_check()
            try:
                states, expect = self._queue.get(timeout=1)
                states, expect = suite_shuffle(states, expect, device=device)
                print(f'\033[1D \033[1D', end='', flush=True)
                states = states.detach().to(device, non_blocking=True)
                expect = expect.detach().to(device, non_blocking=True)
                return states, expect
            except Empty:
                print(f'\033[1D{self.CURSOR[cursor]}', end='', flush=True)
                cursor = (cursor+1) % len(self.CURSOR)

    def __call__(self, size, batch_size, device=DEVICE):
        consumed = 0
        states, expect = [], []
        while consumed < size:
            new_states, new_expect = self._get(device)
            new_states = list(new_states.split(batch_size))
            new_expect = list(new_expect.split(batch_size))
            if new_states[-1].shape[0] < batch_size:
                new_states.pop()
                new_expect.pop()
            while consumed < size and len(new_states) > 0:
                states.append(new_states.pop())
                expect.append(new_expect.pop())
                consumed += batch_size
            if self._queue.empty() or consumed == size:
                print(f'({ufmt(consumed)}h/{ufmt(size)}h) ',
                      end='',
                      flush=True)
        return list(zip(states, expect))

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


def test(dataloader, model, *, loss_fn=None):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()

    num_batches = len(dataloader)
    model.eval()
    test_loss = 0
    with torch.no_grad():
        for X, y in dataloader:
            pred = model(X)
            test_loss += loss_fn(pred, y).item()
    return test_loss / num_batches


def epoch_train(dataloader, model, *, loss_fn=None, optimizer=None):
    if loss_fn is None:
        loss_fn = DEFAULT_LOSS()
    if optimizer is None:
        optimizer = default_optimizer(model.parameters())

    model.train()

    for batch_id, (input, expect) in enumerate(dataloader):
        pred = model(input)
        loss = loss_fn(pred, expect)

        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        optimizer.step()

        to_print = (
            (100*(batch_id+1))//len(dataloader)
            -
            (100*(batch_id))//len(dataloader)
        )
        print("."*to_print, end='', flush=True)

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

    best_loss = test(test_data, model, loss_fn=loss_fn)
    num_inc = 0
    for epoch in range(max_epochs):
        print(f"\n E{epoch+1:<3d} ", end='', flush=True)
        model = epoch_train(train_data,
                            model,
                            loss_fn=loss_fn,
                            optimizer=optimizer)
        new_loss = test(test_data, model, loss_fn=loss_fn)
        loss_change = (new_loss-best_loss)*200/(best_loss+new_loss)
        if new_loss < best_loss:
            print(
                f" (\033[92m{loss_change:<+8.2g}%\033[0m)", end='', flush=True)
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_epoch_inc:
            print(
                f" (\033[33m{loss_change:<+8.2g}%\033[0m)", end='', flush=True)
            num_inc = num_inc + 1
        else:
            print(
                f" (\033[31m{loss_change:<+8.2g}%\033[0m)", end='', flush=True)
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
    best_loss = test(hypertest_data, model, loss_fn=loss_fn)
    print()
    num_inc = 0
    for dset_id in range(max_dsets):
        print(f"Dset {dset_id+1} ", end='', flush=True)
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
        gc_collect()
        if torch.cuda.is_available():
            torch.cuda.empty_cache()

        if save is not None:
            torch.save(model.state_dict(), f"{save}-{dset_id:0>3d}.pth")

        new_loss = test(hypertest_data, model, loss_fn=loss_fn)
        print(" => ", end='')
        loss_change = (new_loss-best_loss)*200/(best_loss+new_loss)
        if new_loss < best_loss:
            print(f"\033[92m{loss_change:<+8.2g}% :)\033[0m", flush=True)
            best_loss = new_loss
            num_inc = 0
        elif num_inc < max_dset_inc:
            num_inc = num_inc + 1
            print(
                f"\033[33m{loss_change:<+8.2g}% :|\033[0m ({num_inc})", flush=True)
        else:
            print(
                f"\033[31m{loss_change:<+8.2g}% :(\033[0m ok, done!", flush=True)
            break

    return model
