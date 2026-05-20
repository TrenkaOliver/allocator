#include "../include/allocator.h"

#include <stdio.h>
#include <stdint.h>
#include <stdalign.h>

#define HEAP_SIZE 65536
#define HEADER_SIZE sizeof(Header)
#define HEADER_ALIGN alignof(Header)

typedef struct Header {
    struct Header *ptr;
    size_t size;
} Header;

union Heap {
    Header initializer;
    char byte_array[HEAP_SIZE];
};

alignas(HEADER_SIZE) static union Heap heap = {.initializer = {.ptr = (Header *)&heap, .size = HEAP_SIZE / HEADER_SIZE}};
static Header *p_free  = (Header *)&heap;

//remaining size is necesarry, because if last allocation occupies the entire heap (byte_array)
//than p_free would point to the header of that allocated block, which means aalloc could allocate
//this block more than one times, while it hasen't been freed
static size_t remaining_size = HEAP_SIZE / HEADER_SIZE;

void print_free_list(void) {
    Header *p = p_free;
    printf("Free list: ");
    int iters = 0;
    do {
        printf("[addr:%p end:%p size:%zu next:%p] -> ", (void*)p, (void*)(p + p->size), p->size, (void*)p->ptr);
        p = p->ptr;
    } while (p != p_free && iters++ < 10);
    printf("END\n");
}

void *aalloc(size_t alignment, size_t size) {
    Header *p, *p_prev, *p_new;
    size_t padded_size;

    alignment = alignment > HEADER_ALIGN ? alignment : HEADER_ALIGN;
    size = (size + HEADER_SIZE - 1) / HEADER_SIZE + 1;    //includes header, size in Header units

    if (remaining_size < size) return NULL;
    
    for (p = (p_prev = p_free)->ptr; ; p_prev = p, p = p->ptr) {
        //add padding so alignment will be correct 
        //allocated block will start "earlier" for correct alignment
        padded_size = size + ((uintptr_t)(p + p->size - size + 1) % alignment) / HEADER_SIZE;

        //see if the padded size fits
        if (p->size >= padded_size) {
            if (p->size == padded_size) {
                p_prev->ptr = p->ptr;
            } else {
                p->size -= padded_size; //modify free block size
                p += p->size; //move p to the allocated header
                p->size = padded_size; //set the size of allocated block
            }
            
            remaining_size -= padded_size;
            p_free = p_prev;
            return p + 1;
        }
        
        if (p == p_free) return NULL;
    }
}

void afree(void *ptr) {
    Header *h, *p;

    h = (Header *)ptr - 1;
    p = p_free;
    
    //pp := p->ptr
    //go through the free linked list untill p, pp, h doesn't have one of the positions below
    //if there's only one free block, p == pp
    //         ...p.h.pp...      || pp...p.h || h.pp...p (a && (b || c) == (a && b) || (a && c)) 
    while (!(p < h && h < p->ptr || p->ptr <= p && (p < h || h < p->ptr))) p = p->ptr;

    remaining_size += h->size;

    //merge pp into h
    if (h + h->size == p->ptr) {
        h->size += p->ptr->size;
        h->ptr = p->ptr->ptr;
    } else {
        h->ptr = p->ptr;
    }

    //merge h into p
    if (p + p->size == h) {
        p->size += h->size;
        p->ptr = h->ptr;
    } else {
        p->ptr = h;
    }

    p_free = p->ptr;
}