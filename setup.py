#!/usr/bin/env python3

from setuptools import setup, Extension
from torch.utils import cpp_extension

setup(
    name='pycoinche',
    include_dirs=[
        'engine',
        'players',
        'torchplayer'],
    ext_modules=[cpp_extension.CppExtension('pycoinche', [
        'engine/dynamic_player.cpp',
        'engine/game_round.cpp',
        'players/random_player.cpp',
        'torchplayer/gengames.cpp',
        'torchplayer/hands_storing.cpp',
        'torchplayer/pygengames.cpp'],
        extra_compile_args=['-std=c++20', '-fopenmp',
                            '-g', '-Wno-deprecated', '-O3'],
    )],
    cmdclass={'build_ext': cpp_extension.BuildExtension}
)
