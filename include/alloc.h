#ifndef ALLOC_H
#define ALLOC_H

#include <stddef.h>

void *myAlloc(size_t size);
void myFree(void *ptr);

#endif // !ALLOC_H
