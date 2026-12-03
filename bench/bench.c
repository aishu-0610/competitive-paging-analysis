/*
 * Benchmark: fast LRU and OPT against the simple reference versions.
 * Build and run from the project root:
 *   gcc -Wall -O2 -Isrc src/paging_sim.c bench/bench.c -o bench_paging && ./bench_paging
 *
 * Workload: a skewed trace (80% of requests go to 20% of the pages),
 * which is closer to real programs than uniform random requests.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "paging_sim.h"

static double seconds(int (*sim)(const Trace *, int), const Trace *t, int k, int *faults) {
    clock_t start = clock();
    *faults = sim(t, k);
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

static Trace *skewed_trace(int n, int pages) {
    int *seq = malloc(n * sizeof(int));
    int hot = pages / 5;
    for (int i = 0; i < n; i++) {
        if (rng_next() % 100 < 80) seq[i] = rng_next() % hot;
        else seq[i] = hot + rng_next() % (pages - hot);
    }
    Trace *t = trace_from_array(seq, n);
    free(seq);
    return t;
}

static void row(const char *name, int n, int k,
                int (*naive)(const Trace *, int), int (*fast)(const Trace *, int),
                const Trace *t) {
    int f_naive, f_fast;
    double t_naive = seconds(naive, t, k, &f_naive);
    double t_fast = seconds(fast, t, k, &f_fast);
    printf("%-4s %9d %6d %12.3f %12.3f %9.0fx %s\n", name, n, k, t_naive, t_fast,
           t_fast > 0 ? t_naive / t_fast : 0.0,
           f_naive == f_fast ? "same faults" : "MISMATCH");
}

int main(void) {
    rng_seed(2026);
    int n = 1000000, pages = 5000;
    Trace *t = skewed_trace(n, pages);

    printf("algo %9s %6s %12s %12s %10s\n", "requests", "k", "naive (s)", "fast (s)", "speedup");
    int ks[] = {64, 256, 512};
    for (int i = 0; i < 3; i++) row("LRU", n, ks[i], simulate_lru_naive, simulate_lru, t);
    for (int i = 0; i < 3; i++) row("OPT", n, ks[i], simulate_opt_naive, simulate_opt, t);

    free_trace(t);
    return 0;
}
