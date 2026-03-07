#include "paging_sim.h"
#include <time.h>

int simulate_fifo(const int requests[], int n, int k) {
    int frames[k];          
    bool in_memory[1000];   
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

int main() {
    srand(time(NULL));

    struct { const char* name; const char* filename; } traces[] = {
        {"Belady short", "traces/belady.txt"},
        {"Long classic", "traces/long.txt"},
        // add more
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

            printf("%s,%d,OPT,%d,1.00\n", traces[t].name, k, opt);
            printf("%s,%d,FIFO,%d,%.2f\n", traces[t].name, k, fifo, (double)fifo / opt);
            printf("%s,%d,LRU,%d,%.2f\n", traces[t].name, k, lru, (double)lru / opt);
            printf("%s,%d,RAND,%.1f,%.2f\n", traces[t].name, k, rand_avg, rand_avg / opt);
        }
        free_trace(req);
    }
    return 0;
}