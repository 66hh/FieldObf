cmake_minimum_required(VERSION 3.20)
project(Obf CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(obf INTERFACE)
target_include_directories(obf INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

option(OBF_BUILD_TESTS "Build tests" ON)

if(OBF_BUILD_TESTS)
    enable_testing()
    add_executable(test_obf tests/test_obf.cpp)
    target_link_libraries(test_obf PRIVATE obf)
    add_test(NAME obf_test COMMAND test_obf)
endif()
