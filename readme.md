# Custom Memory Allocator

A custom dynamic memory allocator written in **C**, built to explore low-level memory management and understand how heap allocation works internally.

The allocator manages memory using memory mappings, maintains a doubly linked list of memory blocks, and supports block splitting and coalescing to reuse memory efficiently.

## Features

- **Dynamic heap management** — Allocates memory regions using `mmap`.
- **16-byte alignment** — Ensures returned memory addresses satisfy 16-byte alignment.
- **Free-list management** — Tracks available memory blocks using a doubly linked free list.
- **Block splitting** — Splits larger free blocks to satisfy smaller allocation requests.
- **Block coalescing** — Merges adjacent free blocks to reduce memory fragmentation.
- **Multiple heaps** — Creates additional heaps when existing ones cannot satisfy an allocation.
- **Heap reclamation** — Releases completely unused heaps back to the operating system using `munmap`.
- **Automated tests** — Includes tests for allocation, deallocation, alignment, heap reuse, and coalescing.
- **Sanitizer support** — Supports AddressSanitizer and UndefinedBehaviorSanitizer.

## How It Works

### Heap Management

The allocator obtains memory from the operating system using `mmap`. Each heap contains metadata and an initial free block.

When the available space in existing heaps is insufficient, another heap is created.

### Block Management

Each heap maintains two linked lists:

- **Physical block list:** Tracks blocks in their order in memory, allowing the allocator to identify adjacent blocks.
- **Free list:** Tracks available blocks, allowing the allocator to search for reusable memory.

### Allocation

When an allocation is requested:

1. The requested size is aligned to 16 bytes.
2. The allocator searches the free lists for a sufficiently large block.
3. If a suitable block is found, it is removed from the free list.
4. If the block is significantly larger than requested, it is split.
5. The allocated memory address is returned.

If no suitable block exists, a new heap is created.

### Deallocation and Coalescing

When memory is freed:

1. The corresponding block is located.
2. The block is marked as free.
3. Adjacent free blocks are merged.
4. The resulting block is added to the free list.

If an entire heap becomes free, its memory mapping is released.

## Building

### Requirements

- C compiler with C17 support
- CMake
- Ninja or another supported build system
- Linux environment

### Compile

Clone the repository:

```bash
git clone https://github.com/K-shik/allocator.git
cd allocator
```

Configure the project:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

Build:

```bash
cmake --build build
```

## Running Tests

Configure with sanitizers enabled:

```bash
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Debug \
    -DALLOCATOR_ENABLE_SANITIZERS=ON
```

Build and run the tests:

```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

## Project Structure

```text
allocator/
├── include/
│   └── alloc.h
├── src/
│   └── alloc.c
├── tests/
│   ├── CMakeLists.txt
│   └── test_allocator.c
├── CMakeLists.txt
└── README.md
```

## Limitations

- The allocator is currently single-threaded and does not provide thread safety.
- Allocation uses a free-list search rather than more advanced allocation strategies.
- It is intended as an educational project and is not a replacement for a production memory allocator.
- Invalid pointers passed to `myFree` are ignored, but the allocator cannot distinguish a stale pointer from a new allocation if the same address is reused.

## Goals

This project was built to develop a deeper understanding of:

- Operating-system memory management.
- Dynamic memory allocation.
- Pointer arithmetic and memory alignment.
- Linked-list data structures.
- Memory fragmentation and coalescing.
- CMake and automated testing.

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.
