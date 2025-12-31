cmake_minimum_required(VERSION 3.5.0)

get_filename_component(LUA_DIR ${CMAKE_CURRENT_LIST_DIR}/../lua ABSOLUTE CACHE)
get_filename_component(LUAINTF_DIR ${CMAKE_CURRENT_LIST_DIR}/../lua-intf ABSOLUTE CACHE)

file(GLOB LUA_SOURCES ${LUA_DIR}/*.c)
file(GLOB LUAINTF_SOURCES ${LUAINTF_DIR}/src/*.cpp)
file(GLOB LUAINTF_HEADERS ${LUAINTF_DIR}/src/include/*.h)

list(REMOVE_ITEM LUA_SOURCES ${LUA_DIR}/onelua.c)

list(FILTER LUAINTF_SOURCES EXCLUDE REGEX "bench")

set(BINDING_SOURCES
    ${LUA_SOURCES}
    ${LUAINTF_SOURCES}
    ${CMAKE_CURRENT_LIST_DIR}/src/image_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/tensor_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/result_builder.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/native_ops.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/img_module.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/sscma_module.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/lua_interface.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/script_context.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/lua_binding.cpp
)

set(BINDING_INCLUDE_DIRS
    ${CMAKE_CURRENT_LIST_DIR}/include
    ${LUAINTF_DIR}/src/include
)

set(BINDING_PRIVATE_INCLUDE_DIRS
    ${LUA_DIR}
)

add_definitions(-DLUAINTF_HEADERS_ONLY=0 -DLUAINTF_LINK_LUA_COMPILED_IN_CXX=1)
set(CMAKE_CXX_STANDARD 20)

set_source_files_properties(${LUA_SOURCES} PROPERTIES LANGUAGE CXX)

component_register(
    COMPONENT_NAME lua-binding
    SRCS ${BINDING_SOURCES}
    INCLUDE_DIRS ${BINDING_INCLUDE_DIRS}
    PRIVATE_INCLUDE_DIRS ${BINDING_PRIVATE_INCLUDE_DIRS}
)
