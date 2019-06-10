cmake_minimum_required(VERSION 3.13)
project(torchplayer)

find_package(Torch REQUIRED)

add_library(torchplayer STATIC
		torch/torchplayer.cpp
)
target_compile_features(torchplayer PRIVATE cxx_std_17)
target_link_libraries(torchplayer PUBLIC coinche::engine torch)
add_library(coinche::torchplayer ALIAS torchplayer)
