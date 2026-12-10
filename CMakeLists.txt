cmake_minimum_required(VERSION 4.2)
project(VLCheap)

set(CMAKE_CXX_STANDARD 17)

set( SRC_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/src" )
set( VENDOR_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/vendor" )

set(PROJECT_SOURCES
        ${SRC_DIR}/main.cpp
)

add_executable(${PROJECT_NAME}
        ${PROJECT_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
        ${VENDOR_DIR}/FFmpeg
)
