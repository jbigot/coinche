import math
import queue
import threading
import torch

from weakref import WeakValueDictionary

from . import _cxx
from .common import ufmt
from ._cxx import gengames, game_shape, result_shape

# Get cpu or gpu device for training.
DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
DEVICE = torch.device(DEVICE)

# parameters
DEFAULT_WINDOW_SIZE = 2
DEFAULT_PROD_ROUNDS = 64*1024


def gengames_nn(model, device=DEVICE):
    model = torch.jit.script(model)
    model.eval()
    model.to(device)
    model = torch.jit.optimize_for_inference(model)
    model = model._c

    def result(s, e):
        return _cxx.gengames_nn(s, e, model, device)
    return result


def suite_shuffle(input, expect, device=DEVICE):
    gs = game_shape
    rs = result_shape
    SHUFS = [(1, 2, 3), (1, 3, 2), (2, 1, 3), (2, 3, 1), (3, 1, 2), (3, 2, 1)]
    expect = expect[None, ...].expand(6, -1, *rs[1:]).reshape(-1, *rs[1:])
    expect = expect.detach().to(device, non_blocking=True)
    input = input.view(-1, *gs[1:-2], 4, gs[-1]//4).detach().to(device)
    res_in = []
    for shuf in SHUFS:
        res_in.append(input[..., (0,)+shuf, :].view(-1, *gs[1:]))
    res_in = torch.cat(res_in).detach().to(device)
    return res_in, expect


class ProducerThread(threading.Thread):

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
            gs = (self.prod_rounds,) + game_shape
            rs = (self.prod_rounds,) + result_shape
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
    class Iterator:
        def __init__(self, data):
            self.data = data
            self.cache_id = 0
            self.batch_id = 0
            self.cache = (torch.empty((0,)), None)

        def _get_cache(self):
            cid = (self.data.device, self.cache_id,)
            self.cache = (self.data.icache.get(cid, None),
                          self.data.ecache.get(cid, None))
            if self.cache[0] is None:
                begin = self.cache_id*self.data.cache_size
                end = begin + self.data.cache_size
                end = max(end, self.data.input.shape[0])
                input = self.data.input[begin:end].to(
                    device=self.data.device,
                    non_blocking=True
                )
                expect = self.data.expect[begin:end].to(
                    device=self.data.device,
                    non_blocking=True
                )
                self.cache = (input, expect)
                self.data.icache[cid] = input
                self.data.ecache[cid] = expect
            ++self.cache_id
            self.batch_id = 0

        def __next__(self):
            global_end = self.cache_id*self.data.cache_size \
                + (self.batch_id+1)*self.data.batch_size
            if global_end > self.data.input.shape[0]:
                raise StopIteration()
            loc_begin = self.batch_id*self.data.batch_size
            loc_end = (self.batch_id+1)*self.data.batch_size
            if loc_end > self.cache[0].shape[0]:
                self._get_cache()
            loc_begin = self.batch_id*self.data.batch_size
            loc_end = (self.batch_id+1)*self.data.batch_size
            self.batch_id = self.batch_id+1
            input = self.cache[0][loc_begin:loc_end].to(dtype=self.data.dtype)
            expect = self.cache[1][loc_begin:loc_end].to(dtype=self.data.dtype)
            print(f"ret {input.shape}, {expect.shape}", flush=True)
            return input, expect

    def __init__(self, input: torch.Tensor, expect: torch.Tensor, batch_size,
                 *,
                 cache_size=(1024**3),  # 1 GB
                 dtype=torch.float,
                 device=DEVICE,
                 ):
        assert input.shape[0] % batch_size == 0, "Invalid shape"
        assert input.shape[0] == expect.shape[0], "Invalid shape"
        self.input = input
        self.expect = expect
        self.batch_size = batch_size
        elemt_size = input.element_size()*math.prod(input.shape[1:])
        elemt_size += expect.element_size()*math.prod(expect.shape[1:])
        self.cache_size = cache_size  # in B
        self.cache_size = (cache_size + elemt_size - 1) // elemt_size
        self.cache_size = (cache_size + batch_size - 1) // batch_size
        self.cache_size *= batch_size  # in elements
        self.cache_size = min(self.cache_size, input.shape[0])
        self.dtype = dtype
        self.device = device

        self.icache = WeakValueDictionary()
        self.ecache = WeakValueDictionary()

    def __len__(self):
        return self.input.shape[0] // self.batch_size

    def __iter__(self):
        return self.Iterator(self)


class Producer:

    CURSOR = ['-', '\\', '|', '/']

    def __init__(self, window=None, prod_rounds=None, gen_func=None):
        if prod_rounds is None:
            prod_rounds = DEFAULT_PROD_ROUNDS
        if window is None:
            window = DEFAULT_WINDOW_SIZE
        if gen_func is None:
            gen_func = gengames

        self._queue = queue.Queue(window)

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
            except queue.Empty:
                print(f'\033[1D{self.CURSOR[cursor]}', end='', flush=True)
                cursor = (cursor+1) % len(self.CURSOR)

    def __call__(self, size, batch_size, *,
                 cache_size=(1024**3),  # 1 GB
                 dtype=torch.float,
                 device=DEVICE,
                 ):
        new_states, new_expect = self._get(torch.device("cpu"))
        states = torch.empty(
            (size, *new_states.shape[1:]), device=torch.device("cpu"), dtype=new_states.dtype)
        expect = torch.empty(
            (size, *new_expect.shape[1:]), device=torch.device("cpu"), dtype=new_expect.dtype)
        consumed = 0
        while consumed < size:
            consumable = min(new_states.shape[0], size-consumed)
            states[consumed:consumed+consumable] = new_states[:consumable]
            expect[consumed:consumed+consumable] = new_expect[:consumable]
            consumed += consumable
            if self._queue.empty() or consumed == size:
                print(f'({ufmt(consumed)}h/{ufmt(size)}h) ',
                      end='',
                      flush=True)
            elif consumed < size:
                new_states, new_expect = self._get(device)
        return TranstypingList(states, expect, batch_size,
                               cache_size=cache_size,
                               dtype=dtype,
                               device=device,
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
    with Producer() as datagen:
        trainset = datagen()
        testset = datagen()
    return trainset, testset
