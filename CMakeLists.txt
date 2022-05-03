cmake_minimum_required(VERSION 3.13)
project(coinche)

set(WITH_PYTORCH OFF
		CACHE STRING
		"Path to pytorch install or OFF"
)
set(WITH_GODOT OFF
		CACHE STRING
		"Path to Godot source or OFF"
)


include_directories(vendor/asio/asio/include/)

add_definitions(-D_GLIBCXX_USE_CXX11_ABI=0)
add_subdirectory(vendor/fmt EXCLUDE_FROM_ALL)

add_subdirectory(engine)

add_subdirectory(players)

add_subdirectory(server)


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
	add_subdirectory(godot)
endif()

if("${WITH_PYTORCH}" OR EXISTS "${WITH_PYTORCH}")
	if(EXISTS "${WITH_PYTORCH}")
		list(INSERT CMAKE_PREFIX_PATH 0 "${WITH_PYTORCH}")
	endif()
	add_subdirectory(torchplayer)
endif()


add_executable(random_console_game
		random_console_game.cpp
)
target_compile_features(random_console_game PRIVATE cxx_std_20)
target_link_libraries(random_console_game PRIVATE coinche::players)

add_executable(combinatory_eval
		combinatory_eval.cpp
)
target_compile_features(combinatory_eval PRIVATE cxx_std_20)
target_link_libraries(combinatory_eval PRIVATE coinche::players)
