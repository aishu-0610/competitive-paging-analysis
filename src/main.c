#include "paging_sim.h"
#include <stdio.h>
#include <time.h>
//hello

int main() {
    srand(time(NULL));

    
    struct { const char* name; const char* filename; } traces[] = {
    {"Belady Anomaly",      "traces/belady_anomaly.txt"},
    {"Long Classic",        "traces/long-classic.txt"},
    {"LRU Bad",             "traces/lru-bad.txt"},
    {"Zipf-like",           "traces/zipf-like.txt"},
    {"Looping Local",       "traces/looping-local.txt"},
    {"FIFO Good",           "traces/fifo-good.txt"},
    {"Mixed Workload",      "traces/mixed-workload.txt"},
    };
    int num_traces = sizeof(traces)/sizeof(traces[0]);

    int ks[] = {3,4,5,8,10,12,16};
    int num_ks = sizeof(ks)/sizeof(ks[0]);

    printf("trace,k,algo,faults,ratio\n");  // CSV header

    for (int t = 0; t < num_traces; t++) {
        int n;
        int* req = load_trace(traces[t].filename, &n);
        if (!req) continue;

        for (int ki = 0; ki < num_ks; ki++) {
            int k = ks[ki];

            int opt = simulate_opt(req, n, k);
            int fifo = simulate_fifo(req, n, k);
            int lru  = simulate_lru(req, n, k);

            // Randomized: average 30 runs
            double rand_sum = 0.0;
            int runs = 30;
            for (int r = 0; r < runs; r++) {
                rand_sum += simulate_random(req, n, k);
            }
            double rand_avg = rand_sum / runs;
            int enhanced = simulate_lru_random_tie(req, n, k);
            
            printf("%s,%d,OPT,%d,1.00\n", traces[t].name, k, opt);
            printf("%s,%d,FIFO,%d,%.2f\n", traces[t].name, k, fifo, (double)fifo / opt);
            printf("%s,%d,LRU,%d,%.2f\n", traces[t].name, k, lru, (double)lru / opt);
            printf("%s,%d,RAND,%.1f,%.2f\n", traces[t].name, k, rand_avg, rand_avg / opt);
            printf("%s,%d,ENHANCED,%d,%.2f\n", traces[t].name, k, enhanced, (double)enhanced / opt);    
        }
        free_trace(req);
    }
    return 0;
}