#ifndef PAGING_SIM_H
#define PAGING_SIM_H

#include <stdio.h>
#include <stdbool.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>

int simulate_fifo(const int requests[], int n, int k);
int simulate_lru(const int requests[], int n, int k);
int simulate_opt(const int requests[], int n, int k);
int simulate_random(const int requests[], int n, int k);
int simulate_lru_random_tie(const int requests[], int n, int k);

int* load_trace(const char* filename, int* n_requests);
void free_trace(int* trace);

#endif
