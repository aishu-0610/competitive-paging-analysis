/*
 * Unit tests for the paging simulator.
 * Build and run from the project root:
 *   gcc -Wall -O2 -Isrc src/paging_sim.c tests/test_paging.c -o test_paging && ./test_paging
 */
#include <stdio.h>
#include "paging_sim.h"

static int passed = 0, failed = 0;

#define CHECK_EQ(name, got, want)                                          \
    do {                                                                   \
        int g_ = (got), w_ = (want);                                       \
        if (g_ == w_) passed++;                                            \
        else { failed++; printf("FAIL %s: got %d, want %d\n", name, g_, w_); } \
    } while (0)

#define CHECK(name, cond)                                                  \
    do {                                                                   \
        if (cond) passed++;                                                \
        else { failed++; printf("FAIL %s\n", name); }                      \
    } while (0)

#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* Textbook example of Belady's anomaly: FIFO does worse with more frames */
static void test_belady_anomaly(void) {
    int seq[] = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    Trace *t = trace_from_array(seq, LEN(seq));
    CHECK_EQ("FIFO belady k=3", simulate_fifo(t, 3), 9);
    CHECK_EQ("FIFO belady k=4", simulate_fifo(t, 4), 10);
    CHECK_EQ("LRU belady k=3", simulate_lru(t, 3), 10);
    CHECK_EQ("LRU belady k=4", simulate_lru(t, 4), 8);
    CHECK_EQ("OPT belady k=3", simulate_opt(t, 3), 7);
    CHECK_EQ("OPT belady k=4", simulate_opt(t, 4), 6);
    free_trace(t);
}

/* Standard OS textbook reference string with 3 frames */
static void test_textbook_string(void) {
    int seq[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    Trace *t = trace_from_array(seq, LEN(seq));
    CHECK_EQ("FIFO textbook k=3", simulate_fifo(t, 3), 15);
    CHECK_EQ("LRU textbook k=3", simulate_lru(t, 3), 12);
    CHECK_EQ("OPT textbook k=3", simulate_opt(t, 3), 9);
    free_trace(t);
}

/* Regression: a page repeated before memory is full used to leave an
 * empty frame (-1) that was later evicted out of bounds. */
static void test_repeat_before_full(void) {
    int seq[] = {1, 1, 2, 3, 4, 1};
    Trace *t = trace_from_array(seq, LEN(seq));
    CHECK_EQ("FIFO repeat k=3", simulate_fifo(t, 3), 5);
    CHECK_EQ("LRU repeat k=3", simulate_lru(t, 3), 5);
    CHECK_EQ("LRU naive repeat k=3", simulate_lru_naive(t, 3), 5);
    CHECK_EQ("OPT repeat k=3", simulate_opt(t, 3), 4);
    CHECK_EQ("OPT naive repeat k=3", simulate_opt_naive(t, 3), 4);
    CHECK_EQ("CLOCK repeat k=3", simulate_clock(t, 3), 5);
    free_trace(t);
}

/* Regression: page ids of 1000 or more used to overflow fixed arrays */
static void test_large_page_ids(void) {
    int seq[] = {5000, 123456, 5000, 999999, 70000, 123456};
    Trace *t = trace_from_array(seq, LEN(seq));
    CHECK_EQ("distinct pages", t->num_pages, 4);
    CHECK_EQ("LRU large ids k=2", simulate_lru(t, 2), 5);
    CHECK_EQ("OPT large ids k=2", simulate_opt(t, 2), 4);
    free_trace(t);
}

/* CLOCK gives page 1 a second chance on a hit, but when every bit is
 * set the hand clears them all and evicts the first frame again. */
static void test_clock_example(void) {
    int seq[] = {1, 2, 3, 1, 4, 1};
    Trace *t = trace_from_array(seq, LEN(seq));
    CHECK_EQ("CLOCK example k=3", simulate_clock(t, 3), 5);
    CHECK_EQ("LRU example k=3", simulate_lru(t, 3), 4);
    free_trace(t);
}

/* With at most k distinct pages, every algorithm faults once per page */
static void test_fits_in_memory(void) {
    int seq[] = {1, 2, 3, 1, 2, 3, 3, 2, 1};
    Trace *t = trace_from_array(seq, LEN(seq));
    rng_seed(7);
    CHECK_EQ("FIFO fits", simulate_fifo(t, 3), 3);
    CHECK_EQ("LRU fits", simulate_lru(t, 3), 3);
    CHECK_EQ("CLOCK fits", simulate_clock(t, 3), 3);
    CHECK_EQ("RAND fits", simulate_random(t, 3), 3);
    CHECK_EQ("MARK fits", simulate_marking(t, 3), 3);
    CHECK_EQ("OPT fits", simulate_opt(t, 3), 3);
    free_trace(t);
}

/* Worst case for LRU: k+1 pages in a loop make LRU fault on every request */
static void test_cyclic_worst_case(void) {
    int k = 4, n = 50, seq[50];
    for (int i = 0; i < n; i++) seq[i] = i % (k + 1);
    Trace *t = trace_from_array(seq, n);
    CHECK_EQ("LRU faults on every request", simulate_lru(t, k), n);
    CHECK_EQ("FIFO faults on every request", simulate_fifo(t, k), n);
    CHECK("OPT much better than LRU", simulate_opt(t, k) * 3 < n);
    free_trace(t);
}

/* Fast versions must match the simple versions, and OPT must never be
 * beaten, on many random traces */
static void test_random_traces(void) {
    rng_seed(12345);
    int seq[3000];
    int mismatch_lru = 0, mismatch_opt = 0, opt_beaten = 0;
    for (int trial = 0; trial < 300; trial++) {
        int n = 50 + rng_next() % 2950;
        int pages = 2 + rng_next() % 60;
        int k = 1 + rng_next() % 20;
        for (int i = 0; i < n; i++) seq[i] = rng_next() % pages;
        Trace *t = trace_from_array(seq, n);
        int opt = simulate_opt(t, k);
        if (simulate_lru(t, k) != simulate_lru_naive(t, k)) mismatch_lru++;
        if (opt != simulate_opt_naive(t, k)) mismatch_opt++;
        if (simulate_fifo(t, k) < opt || simulate_lru(t, k) < opt ||
            simulate_clock(t, k) < opt || simulate_random(t, k) < opt ||
            simulate_marking(t, k) < opt) opt_beaten++;
        free_trace(t);
    }
    CHECK_EQ("fast LRU == naive LRU on 300 random traces", mismatch_lru, 0);
    CHECK_EQ("fast OPT == naive OPT on 300 random traces", mismatch_opt, 0);
    CHECK_EQ("no algorithm beats OPT", opt_beaten, 0);
}

int main(void) {
    test_belady_anomaly();
    test_textbook_string();
    test_repeat_before_full();
    test_large_page_ids();
    test_clock_example();
    test_fits_in_memory();
    test_cyclic_worst_case();
    test_random_traces();
    printf("%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
