cmake_minimum_required(VERSION 3.13)
project(coincheserver)

add_library(godot STATIC IMPORTED)
set_target_properties(godot PROPERTIES
		INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/include/core;${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/include;${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/include/gen;${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/godot_headers"
		IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/bin/libgodot-cpp.linux.debug.64.a"
)

add_library(coinche STATIC
		src/ai_player.cpp
		src/console_player.cpp
		src/game.cpp
		src/polymorphic_player_base.cpp
		src/printing_random_player.cpp
)
target_compile_features(coinche PRIVATE cxx_std_17)

add_library(godotcoinche STATIC
		src/godot_player.cpp
)
target_compile_features(godotcoinche PRIVATE cxx_std_17)
target_link_libraries(godotcoinche PRIVATE coinche godot)

add_executable(coincheserver
		src/main.cpp
)
target_compile_features(coincheserver PRIVATE cxx_std_17)
target_link_libraries(coincheserver PRIVATE coinche)
