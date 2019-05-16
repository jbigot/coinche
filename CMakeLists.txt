cmake_minimum_required(VERSION 3.13)
project(coincheserver)

add_executable(coincheserver
		src/console_player.cpp
		src/main.cpp
		src/polymorphic_player_base.cpp
		src/printing_random_player.cpp
)
target_compile_features(coincheserver PUBLIC cxx_std_17)
# target_compile_options(coincheserver PUBLIC -pg -g)
# target_link_options(coincheserver PUBLIC -pg -g)
