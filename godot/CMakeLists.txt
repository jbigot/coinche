cmake_minimum_required(VERSION 3.13)
project(coinchegodot)

add_library(godotcoinche MODULE
		game_view.cpp
		godot_lib.cpp
)
target_compile_features(godotcoinche PRIVATE cxx_std_23)
target_link_libraries(godotcoinche PUBLIC coinche::engine godot-cpp)
install(TARGETS godotcoinche LIBRARY DESTINATION .)
