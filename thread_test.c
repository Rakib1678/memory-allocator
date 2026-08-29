#include <stdio.h>
#include <pthread.h>
#include "allocator.c"

#define NUM_THREADS 8
#define ALLOCS_PER_THREAD 200

// Each thread hammers the allocator at the same time. If the mutex lock
// works correctly, nothing should crash or corrupt, no matter how the
// threads' timing overlaps.
void *worker(void *arg) {
    long id = (long)arg;
    for (int i = 0; i < ALLOCS_PER_THREAD; i++) {
        size_t size = (i % 7 + 1) * 8;
        void *ptr = my_malloc(size);
        if (ptr) {
            memset(ptr, (int)id, size); // actually write to the memory
        }
        if (i % 3 == 0 && ptr) {
            my_free(ptr);
        }
    }
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];

    printf("Launching %d threads, each doing %d allocations concurrently...\n",
           NUM_THREADS, ALLOCS_PER_THREAD);

    for (long i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, worker, (void*)i);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\nAll threads completed without crashing.\n");
    printf("Final allocator state:\n");
    print_stats();

    return 0;
}
