cmake_minimum_required(VERSION 3.15)
project(memic C CXX)

include(FetchContent)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MINIAUDIO_NO_EXTRA_NODES ON)
set(SOL2_LUA_VERSION "5.4.9")

FetchContent_Declare(lua GIT_REPOSITORY "https://github.com/lua/lua.git" GIT_TAG v5.4.9)
FetchContent_MakeAvailable(lua)

FetchContent_Declare(sol2 GIT_REPOSITORY "https://github.com/ThePhD/sol2.git" GIT_TAG v3.5.0)
FetchContent_MakeAvailable(sol2)

FetchContent_Declare(miniaudio GIT_REPOSITORY "https://github.com/mackron/miniaudio.git" GIT_TAG 0.11.25)
FetchContent_MakeAvailable(miniaudio)

add_library(lua STATIC "${lua_SOURCE_DIR}/onelua.c")

target_compile_definitions(lua PRIVATE MAKE_LIB)
target_include_directories(lua PUBLIC "${lua_SOURCE_DIR}")

add_executable(memic main.cpp)

target_link_libraries(memic PRIVATE lua)
target_link_libraries(memic PRIVATE miniaudio)
target_link_libraries(memic PRIVATE sol2)
