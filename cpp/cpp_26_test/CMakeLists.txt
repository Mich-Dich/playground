
cmake_minimum_required(VERSION              3.10)
project(cpp_26_test)

set(CMAKE_CXX_STANDARD                      26)
set(CMAKE_C_STANDARD_REQUIRED               ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY          ${CMAKE_SOURCE_DIR}/bin)


file(GLOB_RECURSE PLUGIN_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/src/util/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/util/*.cxx"
    "${CMAKE_CURRENT_LIST_DIR}/src/util/*.c"
)

add_executable(cpp_26_test
    src/main.cpp
    ${PLUGIN_SOURCES}
)
target_include_directories(cpp_26_test      PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src
)

target_compile_options(cpp_26_test          PRIVATE
    -std=c++26
    -freflection
)
