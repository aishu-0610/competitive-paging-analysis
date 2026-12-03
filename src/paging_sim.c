#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "paging_sim.h"

/* ------------------------------------------------------------------ */
/* Random numbers                                                      */
/* ------------------------------------------------------------------ */

static uint32_t rng_state = 2463534242u;

void rng_seed(uint32_t seed) {
    rng_state = seed ? seed : 2463534242u;
}

uint32_t rng_next(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

/* ------------------------------------------------------------------ */
/* Traces                                                              */
/* ------------------------------------------------------------------ */

/* Remaps page ids to 0 .. m-1 in order of first appearance,
 * using an open addressing hash table. */
Trace *trace_from_array(const int *pages, int n) {
    if (n <= 0) return NULL;
    Trace *t = malloc(sizeof(Trace));
    t->req = malloc(n * sizeof(int));
    t->n = n;
    t->num_pages = 0;

    int cap = 1;
    while (cap < 2 * n) cap <<= 1;
    int *keys = malloc(cap * sizeof(int));
    int *vals = malloc(cap * sizeof(int));
    bool *used = calloc(cap, sizeof(bool));

    for (int i = 0; i < n; i++) {
        unsigned h = ((unsigned)pages[i] * 2654435761u) & (cap - 1);
        while (used[h] && keys[h] != pages[i]) h = (h + 1) & (cap - 1);
        if (!used[h]) {
            used[h] = true;
            keys[h] = pages[i];
            vals[h] = t->num_pages++;
        }
        t->req[i] = vals[h];
    }
    free(keys);
    free(vals);
    free(used);
    return t;
}

Trace *load_trace(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: cannot open trace file '%s'\n", filename);
        return NULL;
    }
    int cap = 512, n = 0, page;
    int *buf = malloc(cap * sizeof(int));
    while (fscanf(fp, "%d", &page) == 1) {
        if (n == cap) {
            cap *= 2;
            buf = realloc(buf, cap * sizeof(int));
        }
        buf[n++] = page;
    }
    fclose(fp);
    Trace *t = trace_from_array(buf, n);
    free(buf);
    return t;
}

void free_trace(Trace *t) {
    if (!t) return;
    free(t->req);
    free(t);
}

/* ------------------------------------------------------------------ */
/* FIFO                                                                */
/* ------------------------------------------------------------------ */

int simulate_fifo(const Trace *t, int k) {
    int *frames = malloc(k * sizeof(int));
    bool *in_memory = calloc(t->num_pages, sizeof(bool));
    int count = 0, front = 0, faults = 0;

    for (int i = 0; i < t->n; i++) {
        int page = t->req[i];
        if (in_memory[page]) continue;
        faults++;
        if (count < k) {                 /* free frame available */
            frames[count++] = page;
        } else {                         /* evict the oldest page */
            in_memory[frames[front]] = false;
            frames[front] = page;
            front = (front + 1) % k;
        }
        in_memory[page] = true;
    }
    free(frames);
    free(in_memory);
    return faults;
}

/* ------------------------------------------------------------------ */
/* LRU in O(1) per request                                             */
/*   in_memory[page] tells whether the page is resident, and a         */
/*   doubly linked list keeps resident pages from most recent (head)   */
/*   to least recent (tail). A hit moves the page to the head; a fault */
/*   with full memory evicts the tail.                                 */
/* ------------------------------------------------------------------ */

int simulate_lru(const Trace *t, int k) {
    int m = t->num_pages;
    int *prev = malloc(m * sizeof(int));
    int *next = malloc(m * sizeof(int));
    bool *in_memory = calloc(m, sizeof(bool));
    int head = -1, tail = -1, count = 0, faults = 0;

    for (int i = 0; i < t->n; i++) {
        int p = t->req[i];
        if (in_memory[p]) {
            if (p == head) continue;
            /* unlink p */
            next[prev[p]] = next[p];
            if (next[p] != -1) prev[next[p]] = prev[p];
            else tail = prev[p];
        } else {
            faults++;
            if (count == k) {            /* evict least recently used */
                int victim = tail;
                tail = prev[victim];
                if (tail != -1) next[tail] = -1;
                else head = -1;
                in_memory[victim] = false;
                count--;
            }
            in_memory[p] = true;
            count++;
        }
        /* insert p at head */
        prev[p] = -1;
        next[p] = head;
        if (head != -1) prev[head] = p;
        head = p;
        if (tail == -1) tail = p;
    }
    free(prev);
    free(next);
    free(in_memory);
    return faults;
}

/* Reference LRU: timestamps, linear scan for the victim, O(k) per request */
int simulate_lru_naive(const Trace *t, int k) {
    int *frames = malloc(k * sizeof(int));
    long *last_used = malloc(k * sizeof(long));
    int *slot = malloc(t->num_pages * sizeof(int));   /* frame of page or -1 */
    int count = 0, faults = 0;
    for (int p = 0; p < t->num_pages; p++) slot[p] = -1;

    for (int i = 0; i < t->n; i++) {
        int page = t->req[i];
        if (slot[page] != -1) {
            last_used[slot[page]] = i;
            continue;
        }
        faults++;
        int idx;
        if (count < k) {
            idx = count++;
        } else {
            idx = 0;
            for (int j = 1; j < k; j++)
                if (last_used[j] < last_used[idx]) idx = j;
            slot[frames[idx]] = -1;
        }
        frames[idx] = page;
        last_used[idx] = i;
        slot[page] = idx;
    }
    free(frames);
    free(last_used);
    free(slot);
    return faults;
}

/* ------------------------------------------------------------------ */
/* CLOCK (second chance)                                               */
/*   Each frame has a reference bit, set on every access. On a fault  */
/*   the hand sweeps the frames: a page with bit 1 gets its bit        */
/*   cleared (a second chance), the first page with bit 0 is evicted.  */
/* ------------------------------------------------------------------ */

int simulate_clock(const Trace *t, int k) {
    int *frames = malloc(k * sizeof(int));
    bool *ref = calloc(k, sizeof(bool));
    int *slot = malloc(t->num_pages * sizeof(int));
    int count = 0, hand = 0, faults = 0;
    for (int p = 0; p < t->num_pages; p++) slot[p] = -1;

    for (int i = 0; i < t->n; i++) {
        int page = t->req[i];
        if (slot[page] != -1) {
            ref[slot[page]] = true;
            continue;
        }
        faults++;
        int idx;
        if (count < k) {
            idx = count++;
        } else {
            while (ref[hand]) {
                ref[hand] = false;
                hand = (hand + 1) % k;
            }
            idx = hand;
            slot[frames[idx]] = -1;
            hand = (hand + 1) % k;
        }
        frames[idx] = page;
        ref[idx] = true;
        slot[page] = idx;
    }
    free(frames);
    free(ref);
    free(slot);
    return faults;
}

/* ------------------------------------------------------------------ */
/* Random eviction                                                     */
/* ------------------------------------------------------------------ */

int simulate_random(const Trace *t, int k) {
    int *frames = malloc(k * sizeof(int));
    bool *in_memory = calloc(t->num_pages, sizeof(bool));
    int count = 0, faults = 0;

    for (int i = 0; i < t->n; i++) {
        int page = t->req[i];
        if (in_memory[page]) continue;
        faults++;
        if (count < k) {
            frames[count++] = page;
        } else {
            int idx = rng_next() % k;
            in_memory[frames[idx]] = false;
            frames[idx] = page;
        }
        in_memory[page] = true;
    }
    free(frames);
    free(in_memory);
    return faults;
}

/* ------------------------------------------------------------------ */
/* Randomized Marking (Fiat et al., 1991), expected ratio <= 2 H_k     */
/*   The request sequence is split into phases. Every requested page  */
/*   is marked. On a fault, if all resident pages are marked, a new   */
/*   phase starts and all marks are cleared. The victim is chosen     */
/*   uniformly at random among the unmarked resident pages.           */
/*   unmarked[] holds the frame indices of unmarked pages, so picking */
/*   and removing a random one is O(1).                               */
/* ------------------------------------------------------------------ */

int simulate_marking(const Trace *t, int k) {
    int *frames = malloc(k * sizeof(int));
    int *slot = malloc(t->num_pages * sizeof(int));
    int *unmarked = malloc(k * sizeof(int));   /* frame indices */
    int *upos = malloc(k * sizeof(int));       /* position in unmarked[] or -1 */
    int count = 0, num_unmarked = 0, faults = 0;
    for (int p = 0; p < t->num_pages; p++) slot[p] = -1;

    for (int i = 0; i < t->n; i++) {
        int page = t->req[i];
        int idx = slot[page];
        if (idx != -1) {                       /* hit: mark the page */
            int u = upos[idx];
            if (u != -1) {
                int last = unmarked[--num_unmarked];
                unmarked[u] = last;
                upos[last] = u;
                upos[idx] = -1;
            }
            continue;
        }
        faults++;
        if (count < k) {
            idx = count++;
        } else {
            if (num_unmarked == 0) {           /* new phase: unmark all */
                for (int j = 0; j < k; j++) {
                    unmarked[j] = j;
                    upos[j] = j;
                }
                num_unmarked = k;
            }
            int u = rng_next() % num_unmarked;
            idx = unmarked[u];
            int last = unmarked[--num_unmarked];
            unmarked[u] = last;
            upos[last] = u;
            slot[frames[idx]] = -1;
        }
        frames[idx] = page;                    /* new page is marked */
        upos[idx] = -1;
        slot[page] = idx;
    }
    free(frames);
    free(slot);
    free(unmarked);
    free(upos);
    return faults;
}

/* ------------------------------------------------------------------ */
/* OPT (Belady) in O(n log k)                                          */
/*   1. One backward pass fills next_use[i] = the next position where  */
/*      req[i] is requested again (n if never).                        */
/*   2. Resident pages sit in an indexed max heap keyed by next use.   */
/*      On a hit the key grows, so the page sifts up. On a fault with  */
/*      full memory the root (used farthest in the future) is evicted. */
/* ------------------------------------------------------------------ */

typedef struct {
    int *page;      /* heap[i] = page */
    int *key;       /* key[i]  = next use of heap[i] */
    int *where;     /* where[page] = index in heap or -1 */
    int size;
} MaxHeap;

static void heap_swap(MaxHeap *h, int a, int b) {
    int pa = h->page[a], ka = h->key[a];
    h->page[a] = h->page[b]; h->key[a] = h->key[b];
    h->page[b] = pa;         h->key[b] = ka;
    h->where[h->page[a]] = a;
    h->where[h->page[b]] = b;
}

static void sift_up(MaxHeap *h, int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->key[parent] >= h->key[i]) break;
        heap_swap(h, i, parent);
        i = parent;
    }
}

static void sift_down(MaxHeap *h, int i) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, big = i;
        if (l < h->size && h->key[l] > h->key[big]) big = l;
        if (r < h->size && h->key[r] > h->key[big]) big = r;
        if (big == i) break;
        heap_swap(h, i, big);
        i = big;
    }
}

int simulate_opt(const Trace *t, int k) {
    int n = t->n, m = t->num_pages;
    int *next_use = malloc(n * sizeof(int));
    int *last = malloc(m * sizeof(int));
    for (int p = 0; p < m; p++) last[p] = n;
    for (int i = n - 1; i >= 0; i--) {
        next_use[i] = last[t->req[i]];
        last[t->req[i]] = i;
    }

    MaxHeap h;
    h.page = malloc(k * sizeof(int));
    h.key = malloc(k * sizeof(int));
    h.where = malloc(m * sizeof(int));
    h.size = 0;
    for (int p = 0; p < m; p++) h.where[p] = -1;

    int faults = 0;
    for (int i = 0; i < n; i++) {
        int p = t->req[i];
        int w = h.where[p];
        if (w != -1) {                     /* hit: update next use */
            h.key[w] = next_use[i];
            sift_up(&h, w);
            continue;
        }
        faults++;
        if (h.size < k) {
            int j = h.size++;
            h.page[j] = p;
            h.key[j] = next_use[i];
            h.where[p] = j;
            sift_up(&h, j);
        } else {                           /* replace the root */
            h.where[h.page[0]] = -1;
            h.page[0] = p;
            h.key[0] = next_use[i];
            h.where[p] = 0;
            sift_down(&h, 0);
        }
    }
    free(next_use);
    free(last);
    free(h.page);
    free(h.key);
    free(h.where);
    return faults;
}

/* Reference OPT: on each fault, scan ahead to find each frame's next use */
int simulate_opt_naive(const Trace *t, int k) {
    int *frames = malloc(k * sizeof(int));
    bool *in_memory = calloc(t->num_pages, sizeof(bool));
    int count = 0, faults = 0;

    for (int i = 0; i < t->n; i++) {
        int page = t->req[i];
        if (in_memory[page]) continue;
        faults++;
        int idx;
        if (count < k) {
            idx = count++;
        } else {
            int farthest = -1;
            idx = 0;
            for (int j = 0; j < k; j++) {
                int nu = t->n;
                for (int f = i + 1; f < t->n; f++)
                    if (t->req[f] == frames[j]) { nu = f; break; }
                if (nu > farthest) { farthest = nu; idx = j; }
            }
            in_memory[frames[idx]] = false;
        }
        frames[idx] = page;
        in_memory[page] = true;
    }
    free(frames);
    free(in_memory);
    return faults;
}
