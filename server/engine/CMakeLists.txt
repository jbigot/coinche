cmake_minimum_required(VERSION 3.13)
project(coincheengine)

add_library(engine STATIC
		game.cpp
		dynamic_player.cpp
)
target_compile_features(engine PRIVATE cxx_std_17)
set_target_properties(engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(engine PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>)
add_library(coinche::engine ALIAS engine)
