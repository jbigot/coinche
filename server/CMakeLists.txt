cmake_minimum_required(VERSION 3.13)
project(coincheserver)

set(WITH_PYTORCH OFF CACHE STRING "Path to pytorch or OFF")
set(WITH_GODOT OFF CACHE STRING "Path to Godot or OFF")



set(CMAKE_POSITION_INDEPENDENT_CODE ON)



add_library(coinche STATIC
		console_player.cpp
		game.cpp
		dynamic_player.cpp
		printing_random_player.cpp
)
target_compile_features(coinche PRIVATE cxx_std_17)
target_include_directories(coinche PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>)

if(EXISTS "${WITH_PYTORCH}")
	set(ATEN_NO_TEST ON)
	set(BUILD_BINARY ON)
	set(BUILD_PYTHON OFF)
	set(BUILD_CAFFE2_MOBILE OFF)
	set(USE_CUDA OFF)
	set(USE_NCCL OFF)
	set(USE_METAL OFF)
	set(BLAS OpenBLAS)
	set(USE_GFLAGS ON)
	set(USE_GLOG ON)
	set(BUILD_CUSTOM_PROTOBUF OFF)
	set(USE_DISTRIBUTED OFF)
	set(USE_NUMPY OFF)
	add_subdirectory("${WITH_PYTORCH}" pytorch)
# 	list(APPEND CMAKE_PREFIX_PATH "${WITH_PYTORCH}")
# 	find_package(Torch REQUIRED)
	add_library(torchplayer STATIC EXCLUDE_FROM_ALL
			torch/torchplayer.cpp
	)
	target_compile_features(torchplayer PRIVATE cxx_std_17)
	target_link_libraries(torchplayer PUBLIC coinche torch)
endif()


if(EXISTS "${WITH_GODOT}")
	add_subdirectory("${WITH_GODOT}" godot-cpp)
	add_library(godotcoinche MODULE
			godot/game_view.cpp
			godot/godot_lib.cpp
	)
	target_compile_features(godotcoinche PRIVATE cxx_std_17)
	target_link_libraries(godotcoinche PUBLIC coinche godot-cpp)
	install(TARGETS godotcoinche LIBRARY DESTINATION .)
endif()


add_executable(coinchetest
		main.cpp
)
target_compile_features(coinchetest PRIVATE cxx_std_17)
target_link_libraries(coinchetest PRIVATE coinche)
