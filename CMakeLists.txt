cmake_minimum_required(VERSION 3.10)
project(webserv)

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_FLAGS "-Wall -Wextra -Werror")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O3 -g")

include_directories(${PROJECT_SOURCE_DIR}/headers)

add_executable(webserv 
    srces/server.cpp
    srces/HttpServer.cpp
)


