#!/usr/bin/env python3

import sys
from logging import warning

from setuptools import setup
from torch.utils import cpp_extension


def do_setup(Extension, params=None):
    params = [] if params is None else params
    setup(
        name='pycoinche',
        packages=['pycoinche'],
        include_dirs=[
            'engine',
            'players',
            'torchplayer'],
        ext_modules=[Extension(
            'pycoinche._cxx',
            sources=[
                'pycoinche/_cxx.cpp',
                'engine/dynamic_player.cpp',
                'engine/game_round.cpp',
                'players/random_player.cpp',
                'torchplayer/evalplayer.cpp',
                'torchplayer/gengames.cpp',
                'torchplayer/hands_storing.cpp',
            ],
            extra_compile_args=['-std=gnu++20', '-g', '-Wno-deprecated',
                                '-fopenmp', '-O3', '-DNDEBUG',
                                ]+params,
        )],
        entry_points={
            'console_scripts': [
                'pcn_basic=pycoinche.basic:main',
                'pcn_hypertrainer=pycoinche.hypertrainer:main',
                'pcn_multitrainer=pycoinche.multitrainer:main',
                'pcn_recorder=pycoinche.recorder:main',
                'pcn_strainer=pycoinche.strainer:main',
                'pcn_trainer=pycoinche.trainer:main',
                'pcn_tune=pycoinche.tune:main',
            ]
        },
        cmdclass={'build_ext': cpp_extension.BuildExtension},
        install_requires=['tensorboard', 'torch', 'torchinfo', 'ray[tune]',  'ray[default]'],
    )


try:
    do_setup(cpp_extension.CUDAExtension, ['-DUSE_CUDA'])
    print(" *** *** ***   Built with CUDA!   *** *** ***")
except EnvironmentError:
    print(" *** *** ***   Fallback to CUDA-less env   *** *** ***")
    do_setup(cpp_extension.CppExtension)
