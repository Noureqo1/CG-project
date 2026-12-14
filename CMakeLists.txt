cmake_minimum_required(VERSION 3.10) # Define the minimum cmake version that can run this file.
project(Lab3 VERSION 0.2.0) # Define a name & a version for our project. This is unrelated to the executable that we will define later.

# Tell cmake that we want to use C++ 20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)        # Don't build Documentation
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)       # Don't build Tests
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)    # Don't build Examples
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)           # Don't build Installation Information
set(GLFW_USE_HYBRID_HPG ON CACHE BOOL "" FORCE)     # Add variables to use High Performance Graphics Card if available
# This tells cmake to include GLFW's cmake file into our cmake project.
# By doing so, the "glfw" library target will be defined, and we will be able to link it to our executable.
add_subdirectory(vendor/glfw EXCLUDE_FROM_ALL)

# All the engine source files (engine/**/*.cpp), the Phase 1 shapes (shapes/*.cpp) and the game (game/**/*.cpp).
# CONFIGURE_DEPENDS makes the build re-check the folders, so new files are picked up without re-running cmake by hand.
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/engine/*.cpp)
file(GLOB SHAPE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shapes/*.cpp)
# The game built on the engine (game/**/*.cpp): its own components and systems, registered from main.cpp.
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/game/*.cpp)

# This creates a new exectuble called "lab3" (e.g., on windows, it will be called "lab3.exe")
add_executable(lab3
   main.cpp
   ${ENGINE_SOURCES}
   ${SHAPE_SOURCES}
   ${GAME_SOURCES}
   vendor/glad/src/gl.c
)
# This tells the compiler where to find the header files for our project and the libraries.
target_include_directories(lab3 PRIVATE
   ${CMAKE_CURRENT_SOURCE_DIR}  # project headers: "engine/...", "shapes/...", "game/..."
   vendor                       # single-header libraries: <json/json.hpp>, <stb/stb_image.h>, <tinyobj/tiny_obj_loader.h>
   vendor/glfw/include
   vendor/glad/include
   vendor/glm
)
# This tells the linker to link the GLFW library to our executable.
target_link_libraries(lab3 PRIVATE glfw)
# Compilers on windows don't like the fopen function, so we disable the c-runtime security warnings
# This is like adding #define _CRT_SECURE_NO_WARNINGS at the start of each file
target_compile_definitions(lab3 PRIVATE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
   # Read the source files as UTF-8
   target_compile_options(lab3 PRIVATE /utf-8)
endif()
