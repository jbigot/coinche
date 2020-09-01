cmake_minimum_required(VERSION 3.13)
project(torchplayer)

find_package(Torch REQUIRED)

add_library(torchplayer STATIC
		playnn.cpp
		torchopentrainer.cpp
)
target_compile_features(torchplayer PRIVATE cxx_std_17)
target_link_libraries(torchplayer PUBLIC coinche::engine torch)
add_library(coinche::torchplayer ALIAS torchplayer)

add_executable(playnn_test
		playnn.cpp
		playnn_test.cpp
)
target_compile_features(playnn_test PRIVATE cxx_std_17)
target_link_libraries(playnn_test PUBLIC coinche::engine torch)
target_compile_definitions(playnn_test PUBLIC PLAYNN_TEST)

add_executable(playnn_trainer
		playnn_trainer.cpp
)
target_compile_features(playnn_trainer PRIVATE cxx_std_17)
target_link_libraries(playnn_trainer PUBLIC coinche::engine torchplayer torch)
target_compile_definitions(playnn_trainer PUBLIC PLAYNN_TEST)
