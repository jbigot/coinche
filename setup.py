#!/usr/bin/env python3

from setuptools import setup, Extension
from torch.utils import cpp_extension

setup(
    name='pycoinche',
    packages=['pycoinche'],
    include_dirs=[
        'engine',
        'players',
        'torchplayer'],
    ext_modules=[cpp_extension.CppExtension(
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
                            ],
    )],
    entry_points={
        'console_scripts': [
            'coinche_hypertrainer=pycoinche.hypertrainer:main',
            'coinche_recorder=pycoinche.recorder:main',
            'coinche_trainer=pycoinche.trainer:main',
            'coinche_strainer=pycoinche.strainer:main',
            'coinche_tune=pycoinche.tune:main',
        ]
    },
    cmdclass={'build_ext': cpp_extension.BuildExtension},
    install_requires=['torch', 'torchinfo', 'ray[tune]',  'ray[default]'],
)
