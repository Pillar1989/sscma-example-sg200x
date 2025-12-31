cmake_minimum_required(VERSION 3.5.0)

add_executable(test_basic test_basic.cpp)

target_include_directories(test_basic PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/../../components/lua-binding/include
)

set_target_properties(test_basic PROPERTIES LINK_FLAGS "-Wl,--whole-archive")
target_link_libraries(test_basic lua-binding -Wl,--no-whole-archive)

install(TARGETS test_basic DESTINATION bin)
