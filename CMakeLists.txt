cmake_minimum_required(VERSION 3.10.0)
project(compiler CXX)

set(CMAKE_CXX_STANDARD 17)       
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

file(GLOB_RECURSE SOURCES "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/sema/s\\.cpp$")

add_executable(Compiler ${SOURCES})

option(ONLINE_JUDGE "Use online judge input and output" ON)
if(ONLINE_JUDGE)
    target_compile_definitions(Compiler PRIVATE ONLINE_JUDGE=1)
else()
    target_compile_definitions(Compiler PRIVATE ONLINE_JUDGE=0)
endif()

target_compile_options(Compiler PRIVATE -Wall -Wextra)

