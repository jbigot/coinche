cmake_minimum_required(VERSION 3.13)
project(coincheserver)

# -DCMAKE_INSTALL_PREFIX=/home/anarky/data/projets/coincheserver/vendor/torch/ -DATEN_NO_TEST=OFF -DBUILD_BINARY=ON -DBUILD_PYTHON=OFF -DBUILD_CAFFE2_MOBILE=OFF -DUSE_CUDA=OFF -DUSE_NCCL=OFF -DUSE_METAL=OFF -DBLAS=OpenBLAS -DUSE_GFLAGS=ON -DUSE_GLOG=ON -DBUILD_CUSTOM_PROTOBUF=OFF -DUSE_DISTRIBUTED=OFF -DUSE_NUMPY=OFF

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/vendor/torch")
find_package(Torch REQUIRED)

add_library(godot STATIC IMPORTED)
set(GODOT_PATH "${CMAKE_SOURCE_DIR}/vendor/godot-cpp")
set_target_properties(godot PROPERTIES
		INTERFACE_INCLUDE_DIRECTORIES "${GODOT_PATH}/include/core;${GODOT_PATH}/include;${GODOT_PATH}/include/gen;${GODOT_PATH}/godot_headers"
		IMPORTED_LOCATION "${GODOT_PATH}/bin/libgodot-cpp.linux.debug.64.a"
)

add_library(coinche STATIC
		src/console_player.cpp
		src/game.cpp
		src/dynamic_player.cpp
		src/printing_random_player.cpp
)
target_compile_features(coinche PRIVATE cxx_std_17)
target_include_directories(coinche PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/>)

add_library(torchplayer STATIC EXCLUDE_FROM_ALL
		src/torchplayer.cpp
)
target_compile_features(torchplayer PRIVATE cxx_std_17)
target_link_libraries(torchplayer PUBLIC coinche torch)

add_library(godotcoinche MODULE
		src/godot/local_game.cpp
		src/godot/game_view.cpp
		src/godot/godot_lib.cpp
)
target_compile_features(godotcoinche PRIVATE cxx_std_17)
target_link_libraries(godotcoinche PUBLIC coinche godot)

add_executable(coinchetest
		src/main.cpp
)
target_compile_features(coinchetest PRIVATE cxx_std_17)
target_link_libraries(coinchetest PRIVATE coinche)
