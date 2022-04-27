cmake_minimum_required(VERSION 3.13)
project(torchplayer)

find_package(Torch REQUIRED)
find_package(OpenMP REQUIRED)

include_directories(../players/)

add_executable(recorder
		hands_storing.cpp
		recorder.cpp
)
target_compile_features(recorder PRIVATE cxx_std_20)
target_link_libraries(recorder PUBLIC coinche::players OpenMP::OpenMP_CXX torch tbb)
