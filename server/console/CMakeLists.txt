cmake_minimum_required(VERSION 3.13)
project(coincheconsole)

add_executable(coincheconsole
		console_player.cpp
		main.cpp
		printing_random_player.cpp
)
target_compile_features(coincheconsole PRIVATE cxx_std_17)
target_link_libraries(coincheconsole PRIVATE coinche::engine)
