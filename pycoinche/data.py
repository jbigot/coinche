'''Training data: generating it with the C++ engine, augmenting it, batching it.

A state is a [9][32] int8 tensor, as seen by the player to move: rows 0–3 the hands of that
player and the next three, rows 4–6 the cards on the table (right-aligned), rows 7–8 the cards
won by that player's team and the other. Columns are 4 suits × 8 values (7 8 9 J Q K T A),
trump suit first. Its label is a [2] uint8 tensor: the points each team (own first) ends the
round with. The C++ generators fill [rounds][32] of them: 8 turns for each of the 4 players.
'''
import math
import queue
import threading
import time
from copy import deepcopy
from multiprocessing import cpu_count

import torch

from . import _cxx
from .common import hmul, lmul, ufmt, updiv
from ._cxx import gengames, game_shape, result_shape

STATES_SHAPE = _cxx.game_shape
RESULT_SHAPE = _cxx.result_shape

# parameters
DEFAULT_WINDOW_SIZE = 2
DEFAULT_PROD_ROUNDS = 64*1024
DEFAULT_BATCH_SIZE = 1024


def arrange(tens):
    '''
    tens: Tensor([...,3,:])
    result: Tensor([...,6,3,:])
    '''
    tl = []
    for arr in [(0, 1, 2), (0, 2, 1), (1, 0, 2), (1, 2, 0), (2, 0, 1), (2, 1, 0)]:
        tl.append(tens[..., None, arr, :])
    return torch.cat(tl, -3)


def tensors_to_loader(inputs_tensor, expect_tensor, batch_size):
    '''A list of (states, labels) batches, cut in order (no shuffling)'''
    return list(zip(
        torch.split(inputs_tensor, batch_size),
        torch.split(expect_tensor, batch_size)
    ))


def gengames_nn(model, device='cpu'):
    '''A generator function (states, labels) -> None for self-play of model on device

    The four players are EvalPlayers using model; the result fills the given tensors like
    _cxx.gengames does.
    '''
    model = torch.jit.script(deepcopy(model))
    model.eval()
    model.to(device)
    model = torch.jit.optimize_for_inference(model)
    model = model._c

    def result(s, e):
        return _cxx.gengames_nn(s, e, model, device)
    return result


def suite_shuffle(input, expect, res_in=None, res_ex=None):
    '''Augments states [N][9][32] and labels [N][2] six-fold over the orders of the non-trump suits

    The result is ordered permutation-major: all N states in the first order, then all N in
    the second, and so on. res_in and res_ex, when given, receive the result.
    '''
    gs = game_shape
    rs = result_shape
    assert input.shape[1:] == gs[1:], f"invalid input shape: {input.shape}"
    assert expect.shape[1:] == rs[1:], f"invalid expect shape: {expect.shape}"
    SHUFS = [(1, 2, 3), (1, 3, 2), (2, 1, 3), (2, 3, 1), (3, 1, 2), (3, 2, 1)]
    if res_ex is None:
        res_ex = expect[None, ...].expand(6, -1, *rs[1:]).reshape(-1, *rs[1:])
    else:
        for shufid in range(len(SHUFS)):
            beg = shufid*expect.shape[0]
            end = beg + expect.shape[0]
            res_ex[beg:end] = expect
    if res_in is None:
        res_in = torch.empty((6*input.shape[0], *gs[1:]),
                             dtype=input.dtype,
                             device=input.device)
    input = input.view(-1, *gs[1:-1], 4, gs[-1]//4)
    for shufid, shuf in enumerate(SHUFS):
        beg = shufid*input.shape[0]
        end = beg + input.shape[0]
        res_in[beg:end] = input[..., (0,)+shuf, :].view(-1, *gs[1:])
    return res_in, res_ex


class ProducerThread(threading.Thread):
    '''Generates batches of prod_rounds rounds with gen_func, forever, into a queue'''

    def __init__(self, queue, prod_rounds, gen_func):
        super(ProducerThread, self).__init__()

        self._gen_func = gen_func

        self._stop_requested = False
        self._exception = None

        self.prod_rounds = prod_rounds
        self._queue = queue

    def run(self):
        try:
            gs = (self.prod_rounds,) + game_shape
            rs = (self.prod_rounds,) + result_shape
            while not self._stop_requested:
                states = torch.zeros(gs, dtype=torch.int8)
                expectations = torch.zeros(rs, dtype=torch.uint8)

                self._gen_func(states, expectations)

                states = states.view(gs[0]*gs[1], *gs[2:])
                expectations = expectations.view(rs[0]*rs[1], *rs[2:])

                data = (states, expectations)
                while data is not None and not self._stop_requested:
                    time.sleep(1e-5)
                    try:
                        self._queue.put(data, timeout=1)
                        data = None
                    except queue.Full:
                        pass
        except BaseException as e:
            self._exception = e
            raise e

    def health_check(self):
        if self._exception is not None:
            raise self._exception
        if not self.is_alive():
            if self._exception is not None:
                raise self._exception
            raise RuntimeError("dead thread")

    def stop(self, wait=True):
        self._stop_requested = True
        while not self._queue.empty():
            self._queue.get_nowait()
        while wait and self.is_alive():
            self.join(timeout=1)
            while not self._queue.empty():
                self._queue.get_nowait()


class TranstypingList:
    '''Batches over CPU tensors: moves them to a device a cache at a time, converts to dtype,
    optionally augments with suite_shuffle'''
    class Iterator:
        def __init__(self, data, suite_shuffle=False):
            self.data = data
            self.cache_id = 0
            self.batch_id = 0
            self.cache = []
            self.current = None
            self.suite_shuffle = suite_shuffle
            self._cache_fetch()
            self._current_fetch()

        def _cache_get(self, id):
            beg = id*self.data.cache_size
            end = beg + self.data.cache_size
            if end < beg:
                return None
            input = self.data.input[beg:end].to(
                device=self.data.device,
                non_blocking=True
            )
            expect = self.data.expect[beg:end].to(
                device=self.data.device,
                non_blocking=True
            )
            return input, expect

        def _cache_fetch(self):
            # remove used cache
            loc_end = (self.batch_id+1)*self.data.batch_size
            if len(self.cache) > 0 and self.cache[0][0].shape[0] < loc_end:
                self.cache.pop(0)
                self.batch_id = 0
                self.cache_id += 1
            # fetch cache to device
            while len(self.cache) < 2:
                cache = self._cache_get(self.cache_id+len(self.cache))
                if cache is not None:
                    self.cache.append(cache)

        def _current_fetch(self):
            if self.current is not None and self.current[0].shape[0] > 0:
                return
            if len(self.cache) == 0:
                return
            beg = self.batch_id*self.data.batch_size
            end = (self.batch_id+1)*self.data.batch_size
            input = self.cache[0][0][beg:end].to(dtype=self.data.dtype)
            expect = self.cache[0][1][beg:end].to(dtype=self.data.dtype)
            self.batch_id = self.batch_id+1
            if self.suite_shuffle:
                self.current = suite_shuffle(input, expect)
            else:
                self.current = (input, expect)
            self._cache_fetch()

        def __next__(self):
            if self.current[0].shape[0] == 0:
                raise StopIteration()
            input = self.current[0][:self.data.batch_size]
            newcur = self.current[0][self.data.batch_size:]
            expect = self.current[1][:self.data.batch_size]
            newexp = self.current[1][self.data.batch_size:]
            self.current = (newcur, newexp)
            self._current_fetch()
            return input, expect

    def __init__(self, input: torch.Tensor, expect: torch.Tensor, batch_size,
                 *,
                 cache_size=(1024**3),  # 1 GB
                 dtype=torch.float,
                 device='cpu',
                 suite_shuffle=False,
                 ):
        assert input.shape[0] % batch_size == 0, "Invalid shape"
        assert input.shape[0] == expect.shape[0], "Invalid shape"
        self.input = input
        self.expect = expect
        self.batch_size = batch_size
        elemt_size = input.element_size()*math.prod(input.shape[1:])
        elemt_size += expect.element_size()*math.prod(expect.shape[1:])
        # cache_size is in B: convert to elements, then round up to whole batches
        self.cache_size = (cache_size + elemt_size - 1) // elemt_size
        self.cache_size = (self.cache_size + batch_size - 1) // batch_size
        self.cache_size *= batch_size
        self.cache_size = min(self.cache_size, input.shape[0])
        self.suite_shuffle = suite_shuffle
        if suite_shuffle:
            self.factor = 6
        else:
            self.factor = 1
        self.dtype = dtype
        self.device = device

    def __len__(self):
        return self.factor*(self.input.shape[0] // self.batch_size)

    def __iter__(self):
        return self.Iterator(self, suite_shuffle=self.suite_shuffle)


class Producer:
    '''Background data generation: a ProducerThread filling a window of batches; calling it
    returns a TranstypingList of the requested size'''

    CURSOR = ['-', '\\', '|', '/']

    def __init__(self, window=None, prod_rounds=None, gen_func=None, suite_shuffle=False):
        if prod_rounds is None:
            prod_rounds = DEFAULT_PROD_ROUNDS
        if window is None:
            window = DEFAULT_WINDOW_SIZE
        if gen_func is None:
            gen_func = gengames
        self.suite_shuffle = suite_shuffle
        if suite_shuffle:
            self.factor = 6
        else:
            self.factor = 1

        self._queue = queue.Queue(window)

        self._producer = ProducerThread(self._queue, prod_rounds, gen_func)
        self._producer.start()

    def _get(self):
        cursor = 0
        print(f'_', end='', flush=True)
        while True:
            self._producer.health_check()
            try:
                states, expect = self._queue.get(timeout=1)
                print(f'\033[1D \033[1D', end='', flush=True)
                return states, expect
            except queue.Empty:
                print(f'\033[1D{self.CURSOR[cursor]}', end='', flush=True)
                cursor = (cursor+1) % len(self.CURSOR)

    def __call__(self, size, batch_size, *,
                 cache_size=(1024**3),  # 1 GB
                 dtype=torch.float,
                 device='cpu',
                 ):
        size //= self.factor  # data will be duplicated by 6 in TranstypingList
        new_states, new_expect = self._get()
        pin_memory = True if torch.cuda.is_available() else False
        states = torch.empty((size, *new_states.shape[1:]),
                             dtype=new_states.dtype,
                             pin_memory=pin_memory)
        expect = torch.empty((size, *new_expect.shape[1:]),
                             dtype=new_expect.dtype,
                             pin_memory=pin_memory)
        consumed = 0
        while consumed < size:
            consumable = min(new_states.shape[0], size-consumed)
            states[consumed:consumed+consumable] = new_states[:consumable]
            expect[consumed:consumed+consumable] = new_expect[:consumable]
            consumed += consumable
            if self._queue.empty() or consumed == size:
                print(f'({ufmt(self.factor*consumed)}h/{ufmt(self.factor*size)}h) ',
                      end='',
                      flush=True)
            elif consumed < size:
                new_states, new_expect = self._get()
        return TranstypingList(states, expect, batch_size,
                               cache_size=cache_size,
                               dtype=dtype,
                               device=device,
                               suite_shuffle=self.suite_shuffle,
                               )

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


def load_data(data_size=DEFAULT_PROD_ROUNDS*32):
    '''A training and a test set from random play'''
    with Producer() as datagen:
        trainset = datagen()
        testset = datagen()
    return trainset, testset


def gen_loader(data_size,
               batch_size=DEFAULT_BATCH_SIZE,
               gen_func=gengames,
               *,
               shuffle=True,
               device='cpu'):
    '''Batches of data_size states from gen_func, suit-shuffled if shuffle, on device'''
    ratio = 6*game_shape[0] if shuffle else game_shape[0]
    assert data_size % (cpu_count()*16*ratio) == 0
    prod_rounds = data_size//ratio
    pin_memory = (device != torch.device("cpu"))
    ssh = (prod_rounds,) + game_shape
    states = torch.zeros(ssh, dtype=torch.int8, pin_memory=pin_memory)
    esh = (prod_rounds,) + result_shape
    expect = torch.empty(esh, dtype=torch.uint8, pin_memory=pin_memory)
    gen_func(states, expect)
    states, expect = states.to(device).flatten(
        end_dim=1), expect.to(device).flatten(end_dim=1)
    if shuffle:
        states, expect = suite_shuffle(states, expect)
    return tensors_to_loader(states, expect, batch_size)
