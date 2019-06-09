cmake_minimum_required(VERSION 3.13)
project(coincheserver)

set(WITH_PYTORCH OFF
		CACHE STRING
		"Path to pytorch install or OFF"
)
set(WITH_GODOT   OFF
		CACHE STRING
		"Path to Godot source or OFF"
)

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
	list(APPEND CMAKE_PREFIX_PATH "${WITH_PYTORCH}")
	find_package(Torch REQUIRED)
	add_library(torchplayer STATIC EXCLUDE_FROM_ALL
			torch/torchplayer.cpp
	)
	target_compile_features(torchplayer PRIVATE cxx_std_17)
	target_link_libraries(torchplayer PUBLIC coinche torch)
endif()


if(EXISTS "${WITH_GODOT}")
	function(add_godot_dir)
		set(CMAKE_SOURCE_DIR "${CMAKE_BINARY_DIR}/godot-cpp")
		add_subdirectory("${WITH_GODOT}" godot-cpp)
		set_target_properties(godot-cpp PROPERTIES
				ARCHIVE_OUTPUT_DIRECTORY         "${CMAKE_SOURCE_DIR}/bin"
				ARCHIVE_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_SOURCE_DIR}/bin"
				ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin"
				LIBRARY_OUTPUT_DIRECTORY         "${CMAKE_SOURCE_DIR}/bin"
				LIBRARY_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_SOURCE_DIR}/bin"
				LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin"
				RUNTIME_OUTPUT_DIRECTORY         "${CMAKE_SOURCE_DIR}/bin"
				RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_SOURCE_DIR}/bin"
				RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin")
	endfunction()
	add_godot_dir()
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
