add_executable(test_allocator
    testAlloc.c
)

target_link_libraries(test_allocator
    PRIVATE
        allocator
)

target_compile_options(test_allocator
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_test(
    NAME allocator_tests
    COMMAND test_allocator
)
