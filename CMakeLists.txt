cmake_minimum_required(VERSION 3.12.4)

project(ymodem)

set(PUBLIC_HEADER   ${CMAKE_CURRENT_LIST_DIR}
)

set(SOURCES ${CMAKE_CURRENT_LIST_DIR}/*.c
)

build_cmd()
