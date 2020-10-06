cmake_minimum_required(VERSION 3.13)
project(coincheengine)

add_library(engine STATIC
		console_player.cpp
		dynamic_player.cpp
		game.cpp
		game_round.cpp
		minimax_player.cpp
		monte_carlo_player.cpp
		printing.cpp
		random_player.cpp
)
target_compile_features(engine PRIVATE cxx_std_17)
set_target_properties(engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(engine PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>)
add_library(coinche::engine ALIAS engine)

add_executable(random_console_game
		random_console_game.cpp
)
target_compile_features(random_console_game PRIVATE cxx_std_17)
target_link_libraries(random_console_game PRIVATE coinche::engine)

add_executable(combinatory_eval
		combinatory_eval.cpp
)
target_compile_features(combinatory_eval PRIVATE cxx_std_17)
target_link_libraries(combinatory_eval PRIVATE coinche::engine)
