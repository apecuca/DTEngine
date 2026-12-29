cmake_minimum_required(VERSION 3.31.6)

# Variables
set(EXECUTABLE_NAME DTEngineExample)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Project
project(${EXECUTABLE_NAME} 
    LANGUAGES C CXX)

# Config lang
set(CMAKE_CXX_STANDARD			20)
set(CMAKE_CXX_STANDARD_REQUIRED	ON)
set(CMAKE_CXX_EXTENSIONS		OFF)

# Sources and string literals are UTF-8 (the GUI decodes text as UTF-8);
# without this MSVC uses the system codepage for both
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# Engine directory
add_subdirectory(Engine)

# Game directory
# CONFIGURE_DEPENDS: re-runs the glob on every build, so new files are
# picked up without reconfiguring by hand
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Game/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Game/*.hpp"
)

list(APPEND GAME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp"    
)

# 
add_executable(${EXECUTABLE_NAME} ${GAME_SOURCES})

# Link libraries
target_link_libraries(${EXECUTABLE_NAME} 
    PRIVATE
        DTEngine
)

# Copies Engine/resources and Game/Assets next to the executable
dtengine_setup_target(${EXECUTABLE_NAME} ASSETS Game/Assets)