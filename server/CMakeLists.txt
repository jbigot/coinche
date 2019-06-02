cmake_minimum_required(VERSION 3.13)
project(coincheserver)

# set(GODOT_PATH "${CMAKE_SOURCE_DIR}/../vendor/godot-cpp")
# set(PYTORCH_PATH "${CMAKE_CURRENT_BINARY_DIR}/../torch-install")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

list(APPEND CMAKE_PREFIX_PATH "${TORCH_PATH}")
find_package(Torch REQUIRED)

add_subdirectory("${GODOT_PATH}" godot-cpp)

add_library(coinche STATIC
		console_player.cpp
		game.cpp
		dynamic_player.cpp
		printing_random_player.cpp
)
target_compile_features(coinche PRIVATE cxx_std_17)
target_include_directories(coinche PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>)

add_library(torchplayer STATIC EXCLUDE_FROM_ALL
		torch/torchplayer.cpp
)
target_compile_features(torchplayer PRIVATE cxx_std_17)
target_link_libraries(torchplayer PUBLIC coinche torch)

add_library(godotcoinche MODULE
		godot/game_view.cpp
		godot/godot_lib.cpp
)
target_compile_features(godotcoinche PRIVATE cxx_std_17)
target_link_libraries(godotcoinche PUBLIC coinche godot-cpp)
install(TARGETS godotcoinche LIBRARY DESTINATION lib)

add_executable(coinchetest
		main.cpp
)
target_compile_features(coinchetest PRIVATE cxx_std_17)
target_link_libraries(coinchetest PRIVATE coinche)
install(TARGETS coinchetest RUNTIME DESTINATION bin)
