cmake_minimum_required(VERSION 3.20)
project(qwindows_proxy C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(qwindows SHARED src/lib.c)
target_include_directories(qwindows PRIVATE src ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(qwindows PRIVATE user32 kernel32)
set_target_properties(qwindows PROPERTIES
    PREFIX ""
    OUTPUT_NAME "qwindows"
)
