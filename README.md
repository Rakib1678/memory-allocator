# Custom Memory Allocator — CSE 323 Operating System Design

A memory allocator (a custom `malloc`/`free`) built from scratch in C, using real Linux
system calls, an optimized block-reuse strategy, and thread-safe concurrent access.

Built for **CSE 323: Operating System Design**, North South University.

## Short Introduction

Every program relies on something to hand out and track memory — normally this is
invisible, handled by the C standard library. This project replaces that invisible
layer with a hand-built allocator that talks directly to the Linux kernel, compares
two different memory-reuse strategies with real benchmark data, and survives real
concurrent (multi-threaded) stress testing without corruption.

## Features

- **Real system call usage** — uses `sbrk()` to request heap memory directly from the
  Linux kernel (see `src/test_sbrk.c`).
- **Custom `malloc` / `free`** — a from-scratch allocator (`my_malloc` / `my_free`) that
  manages memory as a linked list of blocks, reusing freed memory instead of
  wasting it (see `src/allocator.c`).
- **Optimization: First-Fit vs. Best-Fit** — two allocation strategies implemented
  and benchmarked head-to-head under an identical randomized workload, plus block
  splitting to reduce wasted space (see `src/benchmark.c`).
- **Thread safety** — all shared state is protected with a `pthread_mutex_t` lock,
  stress-tested with 8 concurrent threads performing 1,600 total allocations
  (see `src/thread_test.c`).

## How It Works (Plain-English Overview)

Think of memory as a hallway of lockers. Each locker has a small tag (invisible to
the user) noting its size and whether it's free. When a program asks for memory:

1. The allocator searches existing lockers for one that's free and big enough.
2. If none exists, it calls `sbrk()` — a real system call — to ask Linux to build a
   new locker by extending the program's heap.
3. When a program is done with a locker, it's marked "free" for reuse rather than
   destroyed — avoiding the cost of asking the OS for memory again.
4. If a chosen locker is much bigger than needed, it's split into a used piece and
   a smaller leftover free locker, to reduce wasted space.
5. A lock ensures that if multiple threads ask for memory at the same time, they
   take turns safely instead of corrupting the shared locker list.

## Project Structure

```
├── src/
│   ├── test_sbrk.c      # Demonstrates the raw sbrk() system call
│   ├── allocator.c      # The core allocator: my_malloc / my_free, both strategies, locking
│   ├── benchmark.c      # Benchmarks first-fit vs best-fit under a randomized workload
│   └── thread_test.c    # 8-thread concurrent stress test
├── screenshots/         # Terminal output screenshots (see below)
├── CSE323_Project_Report.docx   # Full technical report (STAR-format challenges, results, references)
└── README.md
```

## Setup / Installation Instructions

This project uses real Linux system calls, so it needs a Linux environment. On
Windows, the easiest way to get one is **WSL (Windows Subsystem for Linux)**.

### 1. Install WSL (Windows users only)
Open PowerShell **as Administrator** and run:
```bash
wsl --install
```
Restart your computer when prompted, then open the "Ubuntu" app from your Start menu.

### 2. Install a C compiler
Inside your Ubuntu/WSL terminal:
```bash
sudo apt update && sudo apt install build-essential -y
```

### 3. Clone this repository
```bash
git clone https://github.com/Rakib1678/memory-allocator.git
cd <repo-folder>/src
```

### 4. Compile and run each program

**System call demo:**
```bash
gcc test_sbrk.c -o test_sbrk
./test_sbrk
```

**Basic allocator demo:**
```bash
gcc allocator.c -o allocator
./allocator
```
> Note: `allocator.c` has no `main()` when used as a library include (see `benchmark.c`
> and `thread_test.c`). To run it standalone, add a `main()` with test calls, or simply
> run the benchmark/thread test below, which already include and exercise it.

**Optimization benchmark (first-fit vs best-fit):**
```bash
gcc benchmark.c -o benchmark
./benchmark
```

**Thread safety stress test:**
```bash
gcc -pthread thread_test.c -o thread_test -lpthread
./thread_test
```

## Sample Benchmark Results

| Strategy   | Total Heap Used (bytes) | Wasted (Free) Memory (bytes) | Time Taken (ms) |
|------------|--------------------------|-------------------------------|------------------|
| First-Fit  | 50,097                   | 16,111                        | 0.602            |
| Best-Fit   | 51,177                   | 18,013                        | 1.041            |

Interestingly, best-fit performed *worse* on this workload — it took ~73% longer
(due to scanning the entire free list every time) and wasted more memory overall
(due to leaving many small, hard-to-reuse fragments behind). Full analysis is in
the technical report.

## GitHub Repository

Full source code, README, setup instructions, and screenshots: [https://github.com/Rakib1678/memory-allocator](https://github.com/Rakib1678/memory-allocator)

## Video Demonstration

A full walkthrough of the project — the `sbrk()` system call running, the allocator
reusing freed memory, the first-fit vs. best-fit benchmark, and the multi-threaded
stress test — is available here:

[Video Demo](https://drive.google.com/drive/u/0/folders/1P-M7z441FqmZO4RAZ6Ad8pmZpMIREok2)

## Screenshots

See the `screenshots/` folder for terminal output from each program:
- `sbrk_demo.png` — real system call output
- `allocator_demo.png` — memory reuse proof
- `benchmark_results.png` — first-fit vs best-fit comparison
- `thread_test.png` — concurrent stress test passing

## Technical Report

The full technical report — including STAR-format writeups of the challenges faced
during development, detailed results, and a comparison with Android's memory
management approach — is included as `CSE323_Project_Report.docx`.

## Course Context

- **Course:** CSE 323 — Operating System Design
- **Department:** Electrical and Computer Engineering, North South University
- **Relevant Course Outcomes:** CO1 (OS construct judgment for resource-constrained
  systems), CO2 (system-level API communication), CO3 (comparison with a modern OS)
