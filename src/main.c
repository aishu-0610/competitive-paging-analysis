/*
 * Runs every algorithm on every trace and frame size, and compares the
 * measured competitive ratio (faults / OPT faults) with the theoretical
 * bound for that algorithm.
 *
 *   gcc -Wall -O2 src/paging_sim.c src/main.c -o sim
 *   ./sim > results/final_results.csv
 *
 * The CSV goes to stdout. A summary of the worst ratio per algorithm
 * goes to stderr.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "paging_sim.h"

#define RUNS 30          /* randomized algorithms are averaged over 30 runs */
#define NUM_ALGOS 6

static const char *ALGO_NAMES[NUM_ALGOS] = {"OPT", "FIFO", "LRU", "CLOCK", "RAND", "MARK"};

static double harmonic(int k) {
    double h = 0.0;
    for (int i = 1; i <= k; i++) h += 1.0 / i;
    return h;
}

/* Upper bound on the competitive ratio with k frames:
 * deterministic algorithms and random eviction are k-competitive,
 * randomized marking is 2*H_k-competitive (H_k = 1 + 1/2 + ... + 1/k). */
static double bound(int algo, int k) {
    if (algo == 0) return 1.0;
    if (algo == 5) return 2.0 * harmonic(k);
    return (double)k;
}

static double worst_ratio[NUM_ALGOS];
static int violations = 0;

static void run_trace(const char *name, const Trace *t, int k) {
    double faults[NUM_ALGOS];
    faults[0] = simulate_opt(t, k);
    faults[1] = simulate_fifo(t, k);
    faults[2] = simulate_lru(t, k);
    faults[3] = simulate_clock(t, k);
    double rsum = 0.0, msum = 0.0;
    for (int r = 0; r < RUNS; r++) {
        rsum += simulate_random(t, k);
        msum += simulate_marking(t, k);
    }
    faults[4] = rsum / RUNS;
    faults[5] = msum / RUNS;

    for (int a = 0; a < NUM_ALGOS; a++) {
        double ratio = faults[a] / faults[0];
        double b = bound(a, k);
        if (ratio > worst_ratio[a]) worst_ratio[a] = ratio;
        if (ratio > b + 1e-9) violations++;
        if (a >= 4) printf("%s,%d,%s,%.1f,%.2f,%.2f\n", name, k, ALGO_NAMES[a], faults[a], ratio, b);
        else printf("%s,%d,%s,%.0f,%.2f,%.2f\n", name, k, ALGO_NAMES[a], faults[a], ratio, b);
    }
}

int main(void) {
    rng_seed(42);   /* fixed seed: the same results on every run */

    struct { const char *name; const char *file; } traces[] = {
        {"Belady Anomaly",   "traces/belady_anomaly.txt"},
        {"Long Classic",     "traces/long-classic.txt"},
        {"LRU Bad",          "traces/lru-bad.txt"},
        {"Zipf-like",        "traces/zipf-like.txt"},
        {"Looping Local",    "traces/looping-local.txt"},
        {"FIFO Good",        "traces/fifo-good.txt"},
        {"Mixed Workload",   "traces/mixed-workload.txt"},
        {"Adversarial FIFO", "traces/adversarial-fifo.txt"},
        {"Adversarial LRU",  "traces/adversarial-lru.txt"},
    };
    int num_traces = sizeof(traces) / sizeof(traces[0]);
    int ks[] = {3, 4, 5, 8, 10, 12, 16};
    int num_ks = sizeof(ks) / sizeof(ks[0]);

    printf("trace,k,algo,faults,ratio,bound\n");

    for (int i = 0; i < num_traces; i++) {
        Trace *t = load_trace(traces[i].file);
        if (!t) continue;
        for (int j = 0; j < num_ks; j++) run_trace(traces[i].name, t, ks[j]);
        free_trace(t);
    }

    /* Cyclic loop over k+1 pages: the worst case for LRU, FIFO and CLOCK.
     * Each request is for the page that was just evicted. */
    for (int j = 0; j < num_ks; j++) {
        int k = ks[j], n = 200 * (k + 1);
        int *seq = malloc(n * sizeof(int));
        for (int i = 0; i < n; i++) seq[i] = i % (k + 1);
        Trace *t = trace_from_array(seq, n);
        run_trace("Cyclic Loop", t, k);
        free_trace(t);
        free(seq);
    }

    fprintf(stderr, "\nWorst measured ratio vs bound (k = %d to %d)\n", ks[0], ks[num_ks - 1]);
    for (int a = 1; a < NUM_ALGOS; a++)
        fprintf(stderr, "  %-6s worst ratio %.2f\n", ALGO_NAMES[a], worst_ratio[a]);
    fprintf(stderr, "Cases above the theoretical bound: %d\n", violations);
    return 0;
}
