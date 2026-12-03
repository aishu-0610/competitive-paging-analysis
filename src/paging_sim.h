#ifndef PAGING_SIM_H
#define PAGING_SIM_H

#include <stdint.h>

/*
 * A trace is a sequence of page requests.
 * load_trace() remaps every page id to a dense id in [0, num_pages),
 * so each algorithm can keep its page table in a plain array of size
 * num_pages. This removes the old fixed size limit on page ids.
 */
typedef struct {
    int *req;       /* requests, already remapped to 0 .. num_pages-1 */
    int n;          /* number of requests */
    int num_pages;  /* number of distinct pages */
} Trace;

Trace *load_trace(const char *filename);
Trace *trace_from_array(const int *pages, int n);
void free_trace(Trace *t);

/* Small seeded random number generator (xorshift32), so that results
 * are the same on every machine. */
void rng_seed(uint32_t seed);
uint32_t rng_next(void);

/* Deterministic online algorithms */
int simulate_fifo(const Trace *t, int k);
int simulate_lru(const Trace *t, int k);        /* O(1) per request */
int simulate_clock(const Trace *t, int k);      /* second chance */

/* Randomized online algorithms (use rng_next) */
int simulate_random(const Trace *t, int k);
int simulate_marking(const Trace *t, int k);    /* randomized marking */

/* Offline optimal (Belady), O(n log k) */
int simulate_opt(const Trace *t, int k);

/* Simple reference versions, kept for testing and benchmarking */
int simulate_lru_naive(const Trace *t, int k);  /* O(k) per request */
int simulate_opt_naive(const Trace *t, int k);  /* scans ahead on each fault */

#endif
