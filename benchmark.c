#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "allocator.c"

// A realistic, randomized allocation pattern: random sizes, random free
// order. This exposes real differences between allocation strategies
// that a neat, regular pattern would hide.
void run_test(int chosen_strategy, const char *label) {
    head = NULL;
    strategy = chosen_strategy;
    srand(42); // fixed seed so both strategies face the EXACT same random pattern

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    #define N 500
    void *ptrs[N];

    // Step 1: allocate N blocks of random sizes between 8 and 200 bytes
    for (int i = 0; i < N; i++) {
        size_t size = (rand() % 193) + 8;
        ptrs[i] = my_malloc(size);
    }

    // Step 2: free blocks in a shuffled (random) order, not a neat pattern
    int indices[N];
    for (int i = 0; i < N; i++) indices[i] = i;
    for (int i = N - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = indices[i]; indices[i] = indices[j]; indices[j] = tmp;
    }
    for (int i = 0; i < N * 0.6; i++) { // free 60% of blocks, in shuffled order
        my_free(ptrs[indices[i]]);
    }

    // Step 3: allocate more random-sized blocks, forcing reuse decisions
    for (int i = 0; i < N / 2; i++) {
        size_t size = (rand() % 65) + 8; // smaller requests: 8-72 bytes
        my_malloc(size);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed_ms = (end.tv_sec - start.tv_sec) * 1000.0 +
                         (end.tv_nsec - start.tv_nsec) / 1e6;

    printf("--- %s ---\n", label);
    print_stats();
    printf("Time taken: %.4f ms\n\n", elapsed_ms);
}

int main() {
    run_test(0, "FIRST-FIT strategy");
    run_test(1, "BEST-FIT strategy");
    return 0;
}
