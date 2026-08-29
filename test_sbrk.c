#include <stdio.h>
#include <unistd.h>

// Demonstrates a real Linux system call: sbrk().
// This proves memory is being requested directly from the OS kernel,
// not simulated in any way.
int main() {
    void *before = sbrk(0);
    printf("Program break BEFORE request: %p\n", before);

    void *new_mem = sbrk(1024);
    printf("sbrk() returned pointer:      %p\n", new_mem);

    void *after = sbrk(0);
    printf("Program break AFTER request:  %p\n", after);

    printf("Bytes gained: %ld\n", (long)after - (long)before);

    return 0;
}
