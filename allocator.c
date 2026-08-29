#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

// Header stored right before every block of memory we hand out.
// Lets us track size, free/used status, and the next block, without
// the user ever seeing this metadata.
typedef struct block {
    size_t size;
    int free;
    struct block *next;
} block_t;

#define BLOCK_SIZE sizeof(block_t)
// Don't bother splitting off a leftover smaller than this - too tiny to be useful
#define MIN_SPLIT_SIZE 16

block_t *head = NULL;
int strategy = 0; // 0 = first-fit, 1 = best-fit

// A mutex is a lock: only ONE thread can hold it at a time. Any thread
// trying to malloc/free must wait its turn to touch the shared block
// list, preventing two threads from corrupting it simultaneously.
pthread_mutex_t alloc_lock = PTHREAD_MUTEX_INITIALIZER;

// Strategy 1: return the FIRST free block big enough (fast, can be wasteful)
block_t *find_first_fit(size_t size) {
    block_t *current = head;
    while (current) {
        if (current->free && current->size >= size) return current;
        current = current->next;
    }
    return NULL;
}

// Strategy 2: scan ALL free blocks, return the SMALLEST one that still fits
// (slower search, but tries to minimize per-allocation waste)
block_t *find_best_fit(size_t size) {
    block_t *current = head;
    block_t *best = NULL;
    while (current) {
        if (current->free && current->size >= size) {
            if (!best || current->size < best->size) best = current;
        }
        current = current->next;
    }
    return best;
}

block_t *find_free_block(size_t size) {
    if (strategy == 1) return find_best_fit(size);
    return find_first_fit(size);
}

// If the chosen block is much bigger than needed, carve off the extra
// as a brand-new free block instead of wasting the whole thing.
void split_block(block_t *block, size_t size) {
    size_t leftover = block->size - size;
    if (leftover >= BLOCK_SIZE + MIN_SPLIT_SIZE) {
        block_t *new_block = (block_t*)((char*)(block + 1) + size);
        new_block->size = leftover - BLOCK_SIZE;
        new_block->free = 1;
        new_block->next = block->next;
        block->size = size;
        block->next = new_block;
    }
}

// Real system call: ask the kernel to extend the heap.
block_t *request_space(block_t *last, size_t size) {
    block_t *block = sbrk(0);
    void *request = sbrk(BLOCK_SIZE + size);
    if (request == (void*) -1) return NULL; // sbrk failed, out of memory
    if (last) last->next = block;
    block->size = size;
    block->next = NULL;
    block->free = 0;
    return block;
}

// Internal allocation logic, WITHOUT locking (only called while holding the lock)
void *my_malloc_unsafe(size_t size) {
    if (size <= 0) return NULL;
    block_t *block;

    if (!head) {
        block = request_space(NULL, size);
        if (!block) return NULL;
        head = block;
    } else {
        block_t *last = head;
        block = find_free_block(size);
        if (!block) {
            while (last->next) last = last->next;
            block = request_space(last, size);
            if (!block) return NULL;
        } else {
            split_block(block, size);
            block->free = 0;
        }
    }
    return (block + 1);
}

// Public, thread-safe malloc: locks before touching shared state.
void *my_malloc(size_t size) {
    pthread_mutex_lock(&alloc_lock);
    void *result = my_malloc_unsafe(size);
    pthread_mutex_unlock(&alloc_lock);
    return result;
}

// Public, thread-safe free: just flips the block's "free" flag.
// Memory is NOT returned to the OS - it stays available for reuse.
void my_free(void *ptr) {
    if (!ptr) return;
    pthread_mutex_lock(&alloc_lock);
    block_t *block = (block_t*)ptr - 1;
    block->free = 1;
    pthread_mutex_unlock(&alloc_lock);
}

// Walks the block list and reports usage/fragmentation stats.
void print_stats() {
    pthread_mutex_lock(&alloc_lock);
    block_t *current = head;
    size_t total = 0, used = 0, wasted = 0;
    int block_count = 0;
    while (current) {
        total += current->size;
        if (current->free) wasted += current->size;
        else used += current->size;
        block_count++;
        current = current->next;
    }
    pthread_mutex_unlock(&alloc_lock);
    printf("Blocks: %d | Total: %zu bytes | Used: %zu | Wasted(free): %zu\n",
           block_count, total, used, wasted);
}
