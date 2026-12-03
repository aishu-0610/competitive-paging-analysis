# Competitive Paging Analysis

Simulation and competitive analysis of online page replacement algorithms against the offline optimal (Belady's algorithm), written in C.

The competitive ratio of an algorithm is its number of page faults divided by the faults of OPT on the same request sequence. The project measures this ratio on several traces and frame sizes, and compares it with the bound that theory gives for each algorithm.

## Algorithms

| Algorithm | Type | How it picks the victim | Theoretical bound |
| --- | --- | --- | --- |
| OPT | Offline | Page whose next use is farthest in the future (Belady) | 1 |
| FIFO | Deterministic | Page that was loaded first | k |
| LRU | Deterministic | Page that was used least recently | k |
| CLOCK | Deterministic | Second chance: pages with the reference bit set are skipped once | k |
| RAND | Randomized | Uniformly random resident page | k |
| MARK | Randomized | Randomized Marking (Fiat et al., 1991): random unmarked page, phases reset the marks | 2·H_k |

H_k = 1 + 1/2 + ... + 1/k, so 2·H_k grows like 2 ln k, much slower than k. Randomized algorithms are averaged over 30 runs with a fixed seed, so every run of the program gives the same numbers.

## Efficient implementations

| Algorithm | Data structure | Time |
| --- | --- | --- |
| LRU | Doubly linked list ordered by recency, plus a page table array that says whether a page is resident. A hit moves the page to the head; a fault evicts the tail. | O(1) per request |
| OPT | One backward pass computes the next use of every request. Resident pages are kept in an indexed max heap keyed by next use. A hit increases the key (sift up); a fault replaces the root (sift down). | O(n log k) total |
| MARK | Array of unmarked frames with a position index, so choosing and removing a random unmarked page is O(1). | O(1) per request, O(k) per phase |

Page ids are remapped to a dense range 0 to m−1 when a trace is loaded (hash table), so any integer page id works and every lookup is an array access.

The simple versions (`simulate_lru_naive`, `simulate_opt_naive`) are kept as references. The tests check that the fast versions give exactly the same fault counts on 300 random traces.

### Benchmark

1,000,000 requests over 5,000 pages, where 80% of requests go to 20% of the pages (`results/benchmark.txt`):

| Algorithm | k | Naive (s) | Fast (s) | Speedup |
| --- | --- | --- | --- | --- |
| LRU | 64 | 0.086 | 0.003 | 25× |
| LRU | 256 | 0.246 | 0.005 | 48× |
| LRU | 512 | 0.331 | 0.005 | 63× |
| OPT | 64 | 5.286 | 0.020 | 266× |
| OPT | 256 | 19.983 | 0.030 | 666× |
| OPT | 512 | 40.171 | 0.035 | 1141× |

The naive OPT scans ahead through the trace for every frame on every fault, so its cost grows with both k and the distance to the next use. The heap version does a single pass.

## Key findings

**Worst case for deterministic algorithms.** On a cyclic loop over k+1 pages, every request is for the page that LRU, FIFO and CLOCK have just evicted, so they fault on every request. Their ratio approaches the bound k, while Randomized Marking stays close to H_k:

| k | FIFO / LRU / CLOCK | RAND | MARK | Bound for MARK (2·H_k) |
| --- | --- | --- | --- | --- |
| 3 | 2.97 | 1.50 | 1.83 | 3.67 |
| 4 | 3.95 | 1.59 | 2.07 | 4.17 |
| 8 | 7.76 | 1.77 | 2.65 | 5.44 |
| 16 | 14.91 | 1.81 | 3.19 | 6.76 |

This matches the theory: no deterministic algorithm can be better than k-competitive, but randomization breaks the adversary's ability to predict the victim. No measured ratio is above its theoretical bound.

**Belady's anomaly.** FIFO gives 9 faults with 3 frames and 10 faults with 4 frames on 1 2 3 4 1 2 5 1 2 3 4 5. CLOCK shows it too (9 faults, then 10), because like FIFO it is not a stack algorithm. LRU and OPT are stack algorithms, so they never show the anomaly.

Full results for every trace are in `results/final_results.csv` (columns: trace, k, algo, faults, ratio, bound).

## Project structure

```
src/paging_sim.h      algorithm and trace interface
src/paging_sim.c      all algorithms, trace loading, random number generator
src/main.c            runs every algorithm on every trace and frame size
tests/test_paging.c   unit tests
bench/bench.c         naive vs fast LRU and OPT on 1,000,000 requests
traces/               request sequences
results/              CSV results and benchmark output
```

## Build and run

```
gcc -Wall -O2 src/paging_sim.c src/main.c -o sim
./sim > results/final_results.csv

gcc -Wall -O2 -Isrc src/paging_sim.c tests/test_paging.c -o test_paging
./test_paging

gcc -Wall -O2 -Isrc src/paging_sim.c bench/bench.c -o bench_paging
./bench_paging
```

## Tests

`tests/test_paging.c` checks:

* Textbook fault counts: Belady's anomaly string and the standard 20 request reference string with 3 frames (FIFO 15, LRU 12, OPT 9)
* A page repeated before memory is full (this used to leave an empty frame that was evicted out of bounds)
* Page ids of 1000 or more (these used to overflow fixed size arrays)
* CLOCK's second chance behaviour
* LRU and FIFO faulting on every request of a cyclic loop
* Fast LRU and OPT matching the naive versions on 300 random traces, and no algorithm ever beating OPT
