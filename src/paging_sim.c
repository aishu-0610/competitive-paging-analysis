#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <limits.h>
#include <time.h>
#include "paging_sim.h"
int simulate_fifo(const int requests[], int n, int k) {
    int frames[k];          
    bool in_memory[4096] = {false};   
    int front = 0, count = 0;  
    int faults = 0;

    for (int i = 0; i < k; i++) 
      frames[i] = -1;
    for (int i = 0; i < 1000; i++) 
      in_memory[i] = false;

    for (int i = 0; i < n; i++) {
        int page = requests[i];
        if (in_memory[page]) 
          continue; 

        faults++;
        if (count < k) {
            frames[count] = page;
            in_memory[page] = true;
            count++;
        } 
        else {
            int victim = frames[front];
            in_memory[victim] = false;
            frames[front] = page;
            in_memory[page] = true;
            front = (front + 1) % k;
        }
    }
    return faults;
}
int simulate_lru(const int requests[], int n, int k) {
    int frames[k];
    int last_used[k];      
    bool in_memory[1000];
    int time = 0;
    int faults = 0;

    for (int i = 0; i < k; i++) {
        frames[i] = -1;
        last_used[i] = -1;
    }
    for (int i = 0; i < 1000; i++) 
        in_memory[i] = false;

    for (int i = 0; i < n; i++) {
        int page = requests[i];
        time++;

        if (in_memory[page]) {
            for (int j = 0; j < k; j++) {
                if (frames[j] == page) {
                    last_used[j] = time;
                    break;
                }
            }
            continue;
        }

        faults++;
        if (time <= k) { 
            frames[time-1] = page;
            last_used[time-1] = time;
            in_memory[page] = true;
        } 
        else {
            int min_time = INT_MAX;
            int victim_idx = -1;
            for (int j = 0; j < k; j++) {
                if (last_used[j] < min_time) {
                    min_time = last_used[j];
                    victim_idx = j;
                }
            }
            int victim = frames[victim_idx];
            in_memory[victim] = false;
            frames[victim_idx] = page;
            last_used[victim_idx] = time;
            in_memory[page] = true;
        }
    }
    return faults;
}

int simulate_opt(const int requests[], int n, int k) {
    int frames[k];
    bool in_memory[1000];
    int faults = 0;

    for (int i = 0; i < k; i++) frames[i] = -1;
    for (int i = 0; i < 1000; i++) in_memory[i] = false;

    for (int i = 0; i < n; i++) {
        int page = requests[i];
        if (in_memory[page]) continue;

        faults++;
        if (i < k) {  // initial fill
            frames[i] = page;
            in_memory[page] = true;
            continue;
        }

        // find victim: farthest next use (or never)
        int farthest = -1;
        int victim_idx = -1;
        for (int j = 0; j < k; j++) {
            int next_use = INT_MAX;
            int p = frames[j];
            for (int f = i + 1; f < n; f++) {
                if (requests[f] == p) {
                    next_use = f;
                    break;
                }
            }
            if (next_use > farthest) {
                farthest = next_use;
                victim_idx = j;
            }
        }

        int victim = frames[victim_idx];
        in_memory[victim] = false;
        frames[victim_idx] = page;
        in_memory[page] = true;
    }
    return faults;
}

int simulate_lru_random_tie(const int requests[], int n, int k) {
    int frames[k];
    int last_used[k];
    bool in_memory[4096] = {false};
    int time = 0;
    int faults = 0;

    for (int i = 0; i < k; i++) {
        frames[i] = -1;
        last_used[i] = -1;
    }

    for (int i = 0; i < n; i++) {
        int page = requests[i];
        time++;

        if (in_memory[page]) {
            for (int j = 0; j < k; j++) {
                if (frames[j] == page) {
                    last_used[j] = time;
                    break;
                }
            }
            continue;
        }

        faults++;
        if (time <= k) {
            frames[time-1] = page;
            last_used[time-1] = time;
            in_memory[page] = true;
        } else {
            // Find min timestamp, but if ties → pick random among them
            int min_time = INT_MAX;
            int candidates[ k ];
            int cand_count = 0;

            for (int j = 0; j < k; j++) {
                if (last_used[j] < min_time) {
                    min_time = last_used[j];
                    cand_count = 0;
                    candidates[cand_count++] = j;
                } else if (last_used[j] == min_time) {
                    candidates[cand_count++] = j;
                }
            }

            // Random among candidates
            int chosen_idx = candidates[ rand() % cand_count ];
            int victim = frames[chosen_idx];
            in_memory[victim] = false;
            frames[chosen_idx] = page;
            last_used[chosen_idx] = time;
            in_memory[page] = true;
        }
    }
    return faults;
}

int simulate_random(const int requests[], int n, int k) {
    int frames[k];
    bool in_memory[1000] = {false};   
    int count = 0;
    int faults = 0;

    for (int i = 0; i < k; i++) 
        frames[i] = -1;

    for (int i = 0; i < n; i++) {
        int page = requests[i];
        if (in_memory[page]) 
            continue;

        faults++;
        if (count < k) {
            frames[count] = page;
            in_memory[page] = true;
            count++;
        } 
        else {
            int victim_idx = rand() % k;
            int victim = frames[victim_idx];
            in_memory[victim] = false;
            frames[victim_idx] = page;
            in_memory[page] = true;
        }
    }
    return faults;
}

int* load_trace(const char* filename, int* n) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open trace file '%s'\n", filename);
        *n = 0;
        return NULL;
    }

    int capacity = 512;
    int* trace = malloc(capacity * sizeof(int));
    if (!trace) {
        fclose(fp);
        *n = 0;
        return NULL;
    }

    *n = 0;
    int page;
    while (fscanf(fp, "%d", &page) == 1) {
        if (*n >= capacity) {
            capacity *= 2;
            int* new_trace = realloc(trace, capacity * sizeof(int));
            if (!new_trace) {
                free(trace);
                fclose(fp);
                *n = 0;
                return NULL;
            }
            trace = new_trace;
        }
        trace[(*n)++] = page;
    }

    fclose(fp);

    if (*n == 0) {
        free(trace);
        return NULL;
    }

    return trace;
}

void free_trace(int* trace) {
    if (trace) free(trace);
}