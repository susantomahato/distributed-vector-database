cmake_minimum_required(VERSION 3.16)
project(distributed-vector-database VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(vdb_warnings INTERFACE)
target_compile_options(vdb_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Werror=return-type
)

add_subdirectory(core)
add_subdirectory(storage)
add_subdirectory(connector)
add_subdirectory(server)
add_subdirectory(client)

option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
