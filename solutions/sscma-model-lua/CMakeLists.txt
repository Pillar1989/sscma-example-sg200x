cmake_minimum_required(VERSION 3.5.0)

project(sscma-model-lua C CXX)

get_filename_component(PROJECT_DIR ${CMAKE_CURRENT_LIST_DIR} ABSOLUTE)

message(STATUS "PROJECT_DIR: ${PROJECT_DIR}")

get_filename_component(ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../" ABSOLUTE)

include(${ROOT_DIR}/cmake/toolchain-riscv64-linux-musl-x86_64.cmake)

message(STATUS "ROOT_DIR: ${ROOT_DIR}")

include(${ROOT_DIR}/cmake/project.cmake)

set(LUA_SRC_DIR ${ROOT_DIR}/components/lua)

set(LUA_SOURCES
    ${LUA_SRC_DIR}/lapi.c
    ${LUA_SRC_DIR}/lauxlib.c
    ${LUA_SRC_DIR}/lbaselib.c
    ${LUA_SRC_DIR}/lcode.c
    ${LUA_SRC_DIR}/lcorolib.c
    ${LUA_SRC_DIR}/lctype.c
    ${LUA_SRC_DIR}/ldblib.c
    ${LUA_SRC_DIR}/ldebug.c
    ${LUA_SRC_DIR}/ldo.c
    ${LUA_SRC_DIR}/ldump.c
    ${LUA_SRC_DIR}/lfunc.c
    ${LUA_SRC_DIR}/lgc.c
    ${LUA_SRC_DIR}/linit.c
    ${LUA_SRC_DIR}/liolib.c
    ${LUA_SRC_DIR}/llex.c
    ${LUA_SRC_DIR}/lmathlib.c
    ${LUA_SRC_DIR}/lmem.c
    ${LUA_SRC_DIR}/loadlib.c
    ${LUA_SRC_DIR}/lobject.c
    ${LUA_SRC_DIR}/lopcodes.c
    ${LUA_SRC_DIR}/loslib.c
    ${LUA_SRC_DIR}/lparser.c
    ${LUA_SRC_DIR}/lstate.c
    ${LUA_SRC_DIR}/lstring.c
    ${LUA_SRC_DIR}/lstrlib.c
    ${LUA_SRC_DIR}/ltable.c
    ${LUA_SRC_DIR}/ltablib.c
    ${LUA_SRC_DIR}/ltm.c
    ${LUA_SRC_DIR}/lundump.c
    ${LUA_SRC_DIR}/lutf8lib.c
    ${LUA_SRC_DIR}/lvm.c
    ${LUA_SRC_DIR}/lzio.c
)

set(LUA_INCLUDE_DIRS
    ${LUA_SRC_DIR}
)

add_library(lua STATIC ${LUA_SOURCES})
target_include_directories(lua PRIVATE ${LUA_INCLUDE_DIRS})
set_target_properties(lua PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(TESTS_SRC_DIR ${PROJECT_DIR}/tests)

set(TESTS_BASIC_SRC ${TESTS_SRC_DIR}/basic/test_basic.cpp)

add_executable(test_basic ${TESTS_BASIC_SRC})
target_include_directories(test_basic PRIVATE ${LUA_BINDING_INCLUDE_DIRS} ${LUA_INCLUDE_DIRS} ${PROJECT_DIR})
target_link_libraries(test_basic PUBLIC lua-binding)
set_target_properties(test_basic PROPERTIES POSITION_INDEPENDENT_CODE ON)




