#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#define ALIGNMENT ((size_t)16)
#define ALIGN(size) (((size + ALIGNMENT - 1) & ~(ALIGNMENT - 1)))
#define DEF_HEAP_SIZE (5 * 1024 * 1024)

struct heap;

struct block {
    bool free;
    size_t size;
    struct block *next;
    struct block *prev;
    struct block *nextFree;
    struct block *prevFree;
    struct heap *pHeap;
    void *returnAddr;
};
#define BLOCK_SIZE (ALIGN(sizeof(struct block)))

struct heap {
    size_t size;
    size_t mappingSize;
    struct block *head;
    struct block *freeHead;
    struct heap *next;
    struct heap *prev;
};
#define HEAP_SIZE (ALIGN(sizeof(struct heap)))

static inline size_t maxSize(size_t a, size_t b) { return a > b ? a : b; }

static struct heap *firstHeap = 0;

static struct heap *initHeap(size_t size) {
    if (size == 0)
        return 0;
    size = ALIGN((maxSize(size, DEF_HEAP_SIZE)));
    if (size > SIZE_MAX - HEAP_SIZE - BLOCK_SIZE) {
        return 0;
    }
    size_t mappingSize = size + HEAP_SIZE + BLOCK_SIZE;
    struct heap *cHeap =
        mmap(0, mappingSize, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (cHeap == MAP_FAILED) {
        return 0;
    }
    struct block *cBlock = (struct block *)((char *)cHeap + HEAP_SIZE);
    cHeap->size = size;
    cHeap->mappingSize = mappingSize;
    cHeap->freeHead = cBlock;
    cHeap->head = cBlock;
    cHeap->next = 0;
    cHeap->prev = 0;
    cBlock->next = 0;
    cBlock->size = size;
    cBlock->nextFree = 0;
    cBlock->prevFree = 0;
    cBlock->free = true;
    cBlock->prev = 0;
    cBlock->pHeap = cHeap;
    cBlock->returnAddr = (char *)cBlock + BLOCK_SIZE;
    return cHeap;
}
static void remFree(struct block *cBlock) {
    struct heap *cHeap = cBlock->pHeap;
    if (cHeap->freeHead == cBlock) {
        cHeap->freeHead = cBlock->nextFree;
    }
    if (cBlock->nextFree) {
        cBlock->nextFree->prevFree = cBlock->prevFree;
    }
    if (cBlock->prevFree) {
        cBlock->prevFree->nextFree = cBlock->nextFree;
    }
    cBlock->prevFree = cBlock->nextFree = 0;
}
static void addFree(struct block *cBlock) {
    struct heap *cHeap = cBlock->pHeap;
    cBlock->prevFree = 0;
    cBlock->nextFree = cHeap->freeHead;
    if (cHeap->freeHead)
        cHeap->freeHead->prevFree = cBlock;
    cHeap->freeHead = cBlock;
}

static void split(struct block *cBlock, size_t size) {
    if (!cBlock || size == 0)
        return;
    struct block *nBlock = (struct block *)((char *)cBlock + BLOCK_SIZE + size);
    nBlock->returnAddr = (char *)nBlock + BLOCK_SIZE;
    nBlock->size = cBlock->size - size - BLOCK_SIZE;
    cBlock->size = size;
    nBlock->free = true;
    nBlock->pHeap = cBlock->pHeap;
    addFree(nBlock);
    nBlock->next = cBlock->next;
    if (cBlock->next)
        cBlock->next->prev = nBlock;
    cBlock->next = nBlock;
    nBlock->prev = cBlock;
}

static inline struct block *mergeBack(struct block *cBlock) {
    struct block *prevBlock = cBlock->prev;
    prevBlock->next = cBlock->next;
    prevBlock->size += BLOCK_SIZE + cBlock->size;
    if (cBlock->next)
        cBlock->next->prev = prevBlock;
    return prevBlock;
}

static inline void mergeFront(struct block *cBlock) {
    struct block *nextBlock = cBlock->next;
    cBlock->size += nextBlock->size + BLOCK_SIZE;
    cBlock->next = nextBlock->next;
    if (nextBlock->next)
        nextBlock->next->prev = cBlock;
}

void *myAlloc(size_t size) {
    if (size == 0 || size > SIZE_MAX - (ALIGNMENT - 1)) {
        return 0;
    }
    size = ALIGN(size);
    if (!firstHeap) {
        firstHeap = initHeap(size);
        if (!firstHeap) {
            return 0;
        }
        firstHeap->prev = 0;
    }
    struct heap *cHeap = firstHeap;
    struct heap *lastHeap = 0;
    struct block *cBlock;
    while (cHeap) {
        lastHeap = cHeap;
        cBlock = cHeap->freeHead;
        while (cBlock) {
            if (cBlock->size >= size) {
                remFree(cBlock);
                if (cBlock->size - size >= BLOCK_SIZE + 2 * ALIGNMENT) {
                    split(cBlock, size);
                }
                cBlock->free = false;
                return cBlock->returnAddr;
            }
            cBlock = cBlock->nextFree;
        }
        cHeap = cHeap->next;
    }

    lastHeap->next = initHeap(size);
    if (!lastHeap->next)
        return 0;
    lastHeap->next->prev = lastHeap;
    lastHeap = lastHeap->next;
    cBlock = lastHeap->freeHead;
    remFree(cBlock);
    cBlock->free = false;
    if (cBlock->size >= size + BLOCK_SIZE + 2 * ALIGNMENT) {
        split(cBlock, size);
    }
    return cBlock->returnAddr;
}

static struct block *findBlock(void *ptr) {
    struct heap *cHeap = firstHeap;

    while (cHeap) {
        struct block *cBlock = cHeap->head;

        while (cBlock) {
            if (cBlock->returnAddr == ptr)
                return cBlock;
            cBlock = cBlock->next;
        }
        cHeap = cHeap->next;
    }
    return 0;
}

void myFree(void *ptr) {
    if (!ptr)
        return;
    struct block *cBlock = findBlock(ptr);
    if ((!cBlock) || cBlock->free) {
        return;
    }
    cBlock->free = true;
    while (cBlock->next && cBlock->next->free) {
        remFree(cBlock->next);
        mergeFront(cBlock);
    }
    while (cBlock->prev && cBlock->prev->free) {
        remFree(cBlock->prev);
        cBlock = mergeBack(cBlock);
    }

    addFree(cBlock);
    if (cBlock->pHeap->head == cBlock && !cBlock->next) {
        struct heap *cHeap = cBlock->pHeap;
        if (cHeap == firstHeap) {
            firstHeap = cHeap->next;
        }
        if (cHeap->next) {
            cHeap->next->prev = cHeap->prev;
        }
        if (cHeap->prev) {
            cHeap->prev->next = cHeap->next;
        }
        munmap(cHeap, cHeap->mappingSize);
    }
}

void *myCalloc(size_t count, size_t size) {
    if (size == 0 || count <= 0)
        return NULL;
    if (count > SIZE_MAX / size)
        return NULL;
    size = (size * count);
    void *ptr = myAlloc(size);
    if (!ptr)
        return NULL;
    memset(ptr, 0, size);
    return ptr;
}
