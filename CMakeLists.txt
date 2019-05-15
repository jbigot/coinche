cmake_minimum_required(VERSION 3.13)
project(coincheserver)

add_executable(coincheserver
		src/console_player.cpp
		src/game.cpp
		src/main.cpp
		src/player.cpp
		src/printing_random_player.cpp
		src/random_player.cpp
)
target_compile_features(coincheserver PUBLIC cxx_std_17)
