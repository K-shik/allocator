#include "alloc.h"
#include <stdint.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_basic_allocation(void) {
    int *x = myAlloc(sizeof(int));

    assert(x != NULL);

    *x = 42;
    assert(*x == 42);

    myFree(x);
}

static void test_multiple_allocations(void) {
    int *a = myAlloc(sizeof(int));
    int *b = myAlloc(sizeof(int));
    int *c = myAlloc(sizeof(int));

    assert(a != NULL);
    assert(b != NULL);
    assert(c != NULL);

    *a = 10;
    *b = 20;
    *c = 30;

    assert(*a == 10);
    assert(*b == 20);
    assert(*c == 30);

    myFree(a);
    myFree(b);
    myFree(c);
}

static void test_different_sizes(void) {
    char *a = myAlloc(32);
    char *b = myAlloc(256);
    char *c = myAlloc(4096);

    assert(a != NULL);
    assert(b != NULL);
    assert(c != NULL);

    memset(a, 'A', 32);
    memset(b, 'B', 256);
    memset(c, 'C', 4096);

    assert(a[31] == 'A');
    assert(b[255] == 'B');
    assert(c[4095] == 'C');

    myFree(a);
    myFree(b);
    myFree(c);
}

static void test_null_free(void) { myFree(NULL); }

static void test_forward_coalescing(void) {
    void *a = myAlloc(1024);
    void *b = myAlloc(1024);
    void *c = myAlloc(1024);

    assert(a != NULL);
    assert(b != NULL);
    assert(c != NULL);

    myFree(b);
    myFree(c);

    void *merged = myAlloc(2048);
    assert(merged == b);

    myFree(a);
    myFree(merged);
}
static void test_backward_coalescing(void) {
    void *a = myAlloc(1024);
    void *b = myAlloc(1024);
    void *c = myAlloc(1024);

    assert(a != NULL);
    assert(b != NULL);
    assert(c != NULL);

    myFree(a);
    myFree(b);

    void *merged = myAlloc(2048);
    assert(merged == a);

    myFree(merged);
    myFree(c);
}
static void test_multiple_heaps(void) {
    void *a = myAlloc(3 * 1024 * 1024);
    void *b = myAlloc(3 * 1024 * 1024);

    assert(a != NULL);
    assert(b != NULL);

    memset(a, 'A', 3 * 1024 * 1024);
    memset(b, 'B', 3 * 1024 * 1024);

    assert(((char *)a)[0] == 'A');
    assert(((char *)b)[0] == 'B');

    myFree(a);
    myFree(b);
}

static void test_heap_reuse(void) {
    void *a = myAlloc(3 * 1024 * 1024);
    assert(a != NULL);

    myFree(a);

    void *b = myAlloc(1024);
    assert(b != NULL);

    myFree(b);
}

static void test_alignment(void) {
    for (size_t size = 1; size <= 64; size++) {
        void *ptr = myAlloc(size);

        assert(ptr != NULL);
        assert((uintptr_t)ptr % 16 == 0);

        myFree(ptr);
    }
}

static void test_zero_allocation(void) {
    void *ptr = myAlloc(0);

    assert(ptr == NULL);
}

static void test_size_overflow(void) {

    void *ptr = myAlloc(SIZE_MAX);

    assert(ptr == NULL);
}

static void test_double_free(void) {
    void *ptr = myAlloc(128);

    assert(ptr != NULL);

    myFree(ptr);
    myFree(ptr);
}

static void test_invalid_free(void) {
    int value = 42;

    myFree(&value);
}

int main(void) {
    test_basic_allocation();
    test_multiple_allocations();
    test_different_sizes();
    test_null_free();
    test_forward_coalescing();
    test_backward_coalescing();
    test_multiple_heaps();
    test_heap_reuse();
    test_alignment();
    test_zero_allocation();
    test_size_overflow();
    test_invalid_free();
    test_double_free();
    printf("All allocator tests passed.\n");

    return 0;
}
