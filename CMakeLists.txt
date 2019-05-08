cmake_minimum_required(VERSION 3.13)
project(coinceserver)

add_executable(coincheserver src/main.cpp src/round.cpp src/deck.cpp)
target_compile_features(coincheserver PUBLIC cxx_std_17)
