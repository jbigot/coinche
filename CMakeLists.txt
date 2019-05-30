cmake_minimum_required(VERSION 3.13)
project(coincheserver)

# -DCMAKE_INSTALL_PREFIX=/home/anarky/data/projets/coincheserver/vendor/torch/ -DATEN_NO_TEST=OFF -DBUILD_BINARY=ON -DBUILD_PYTHON=OFF -DBUILD_CAFFE2_MOBILE=OFF -DUSE_CUDA=OFF -DUSE_NCCL=OFF -DUSE_METAL=OFF -DBLAS=OpenBLAS -DUSE_GFLAGS=ON -DUSE_GLOG=ON -DBUILD_CUSTOM_PROTOBUF=OFF -DUSE_DISTRIBUTED=OFF -DUSE_NUMPY=OFF

list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/vendor/torch")
find_package(Torch REQUIRED)

add_library(godot STATIC IMPORTED)
set_target_properties(godot PROPERTIES
		INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/include/core;${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/include;${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/include/gen;${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/godot_headers"
		IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot-cpp/bin/libgodot-cpp.linux.debug.64.a"
)

add_library(coinche STATIC
		src/console_player.cpp
		src/game.cpp
		src/dynamic_player.cpp
		src/printing_random_player.cpp
		src/torchplayer.cpp
)
target_compile_features(coinche PRIVATE cxx_std_17)
target_link_libraries(coinche PUBLIC torch)

add_library(godotcoinche STATIC
		src/godot_game.cpp
		src/godot_player.cpp
)
target_compile_features(godotcoinche PRIVATE cxx_std_17)
target_link_libraries(godotcoinche PRIVATE coinche godot)

add_executable(coincheserver
		src/main.cpp
)
target_compile_features(coincheserver PRIVATE cxx_std_17)
target_link_libraries(coincheserver PRIVATE coinche)
