cmake_minimum_required(VERSION 3.18)
project(coincheplayers)

add_library(players STATIC
		console_player.cpp
		minimax_player.cpp
		monte_carlo_player.cpp
		printing.cpp
		random_player.cpp
)
target_compile_features(players PRIVATE cxx_std_17)
set_target_properties(players PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(players PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>)
target_link_libraries(players coinche::engine)
add_library(coinche::players ALIAS players)
