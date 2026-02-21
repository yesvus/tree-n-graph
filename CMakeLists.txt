cmake_minimum_required(VERSION 3.25)

project(
    tree-n-graph
    VERSION 1.0.0
    DESCRIPTION "Modern C++ BST and Graph implementations"
    LANGUAGES CXX
)

# ── Compiler requirements ─────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Compile options ───────────────────────────────────────────────────────────
add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wsign-conversion
)

# ── Header-only library target ────────────────────────────────────────────────
add_library(tng INTERFACE)
target_include_directories(tng INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ── Demo executable ───────────────────────────────────────────────────────────
add_executable(demo src/main.cpp)
target_link_libraries(demo PRIVATE tng)
