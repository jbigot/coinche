cmake_minimum_required(VERSION 3.13)
project(coincheserver)

add_executable(coincheserver
		src/deck.cpp
		src/game.cpp
		src/main.cpp
)
target_compile_features(coincheserver PUBLIC cxx_std_17)
