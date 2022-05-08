cmake_minimum_required(VERSION 3.13)
project(coincheserver)

find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)

add_executable(coincheserver
		server.cpp
		session.cpp
)
target_precompile_headers(coincheserver
	PUBLIC
		"<asio.hpp>"
		"<asio/ssl.hpp>"
)
target_compile_features(coincheserver PRIVATE cxx_std_20)
target_link_libraries(coincheserver PRIVATE coinche::engine Threads::Threads OpenSSL::SSL)
