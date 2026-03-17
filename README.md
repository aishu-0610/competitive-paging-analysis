# Competitive Paging Analysis
Simulation and competitive analysis of online page replacement algorithms versus offline optimal (Belady's algorithm).

## Algorithms Implemented
- **FIFO** – First In First Out
- **LRU** – Least Recently Used
- **Randomized** – Uniform random eviction (averaged over 30 runs)
- **OPT** – Offline Optimal (Belady's algorithm)
- **ENHANCED** – LRU with random tie-breaker (small proposed improvement)

## Key Findings
- FIFO clearly exhibits **Belady's anomaly** (ratio up to **1.67×** at k=4)
- LRU performs best on locality-heavy traces (often close to 1.0× OPT)
- Randomized is competitive and sometimes outperforms FIFO
- The small enhancement (LRU + random tie) shows slight but consistent improvement in adversarial cases

## Results
Full experimental results are available in `results/final_results.csv`

## How to Build and Run
```bash
gcc -Wall -g src/paging_sim.c src/main.c -o sim
./sim > results/output.csv