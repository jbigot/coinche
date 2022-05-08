cmake_minimum_required(VERSION 3.13)
project(torchplayer)

find_package(Torch REQUIRED)
find_package(OpenMP REQUIRED)
find_package(pybind11 2.3.0 REQUIRED)

include_directories(../players/)

add_executable(recorder
		evalplayer.cpp
		gengames.cpp
		hands_storing.cpp
		recorder.cpp
)
target_precompile_headers(recorder PUBLIC "<torch/torch.h>")
target_compile_features(recorder PRIVATE cxx_std_20)
target_link_libraries(recorder PUBLIC coinche::players OpenMP::OpenMP_CXX fmt::fmt torch)
