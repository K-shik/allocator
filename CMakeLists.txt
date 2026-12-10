cmake_minimum_required(VERSION 3.20)

project(allocator
    VERSION 1.0.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(allocator STATIC 
    src/alloc.c
)

target_include_directories(allocator
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(
    allocator
    PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
    -Wstrict-prototypes
)

option(ALLOCATOR_BUILD_TESTS "Build allocator tests" ON)

if(ALLOCATOR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

option(ALLOCATOR_ENABLE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)

if(ALLOCATOR_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(allocator PRIVATE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )

    target_link_options(allocator INTERFACE
        -fsanitize=address,undefined
    )
endif()
