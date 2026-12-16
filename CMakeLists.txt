cmake_minimum_required(VERSION 4.2)
set(CMAKE_TOOLCHAIN_FILE
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/vcpkg/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "")

project(VLCheap)

set(CMAKE_CXX_STANDARD 17)

set( VENDOR_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/vendor" )

find_package(FFMPEG REQUIRED)

add_executable(${PROJECT_NAME} 
        src/main.cpp
        src/Shader.cpp
        src/Pipeline.cpp
        src/RenderDevice.cpp
        src/VideoDecoder.cpp
        src/Texture.cpp
        src/Texture.h
)

target_include_directories(${PROJECT_NAME} PRIVATE ${FFMPEG_INCLUDE_DIRS})
target_link_directories(${PROJECT_NAME} PRIVATE ${FFMPEG_LIBRARY_DIRS})
target_link_libraries(${PROJECT_NAME} PRIVATE ${FFMPEG_LIBRARIES})

set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
add_subdirectory(${VENDOR_DIR}/SDL EXCLUDE_FROM_ALL)
target_link_libraries(${PROJECT_NAME} PRIVATE SDL3::SDL3)

target_compile_definitions(${PROJECT_NAME} PRIVATE
        SHADERS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/shaders/"
        ASSET_PATH="${CMAKE_CURRENT_SOURCE_DIR}/asset/"
)