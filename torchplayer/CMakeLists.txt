cmake_minimum_required(VERSION 3.13)
project(torchplayer)

find_package(Torch REQUIRED)

add_library(torchplayer STATIC
		playnn.cpp
)
target_compile_features(torchplayer PRIVATE cxx_std_20)
target_link_libraries(torchplayer PUBLIC coinche::engine torch)
add_library(coinche::torchplayer ALIAS torchplayer)

add_library(handsvalnn STATIC
		handsvalnn.cpp
)
target_compile_features(handsvalnn PRIVATE cxx_std_20)
target_link_libraries(handsvalnn PUBLIC coinche::engine torch)
add_library(coinche::handsvalnn ALIAS handsvalnn)

add_executable(playnn_test
		playnn.cpp
		playnn_test.cpp
)
target_compile_features(playnn_test PRIVATE cxx_std_23)
target_link_libraries(playnn_test PUBLIC coinche::engine torch)
target_compile_definitions(playnn_test PUBLIC PLAYNN_TEST)

add_executable(recorder
		hands_storing.cpp
		recorder.cpp
)
target_compile_features(recorder PRIVATE cxx_std_23)
target_link_libraries(recorder PUBLIC coinche::players torch)
