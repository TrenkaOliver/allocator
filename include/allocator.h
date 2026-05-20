#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

void *aalloc(size_t align, size_t size);
void afree(void *ptr);

void print_free_list(void);

void allocator_full_test_suite(void);

#endif