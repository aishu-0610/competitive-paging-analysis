# Competitive Analysis of Online Paging Algorithms

## 1. Introduction
Operating systems must make page replacement decisions online, without knowing future memory references. This project implements classic online algorithms and a randomized algorithm from competitive analysis, and compares them with the offline optimal algorithm (OPT, Belady's algorithm) using the competitive ratio.

**Project goals:**
- Measure competitive ratios and compare them with the theoretical bounds
- Show why no deterministic online algorithm can do better than k, and how randomization helps
- Analyse performance under different workload patterns
- Implement LRU and OPT efficiently enough to run on traces of a million requests

## 2. Algorithms
- **FIFO**: evicts the page loaded first. Bound: k.
- **LRU**: evicts the page used least recently. Bound: k. O(1) per request with a doubly linked list and a page table array.
- **CLOCK**: second chance; each frame has a reference bit set on every access, and the hand clears bits until it finds a page with bit 0. Bound: k.
- **Randomized (RAND)**: evicts a uniformly random resident page. Bound: k.
- **Randomized Marking (MARK)**: splits the sequence into phases, marks every requested page, and evicts a random unmarked page; when all pages are marked, a new phase starts. Bound: 2·H_k (Fiat et al., 1991).
- **OPT (Belady)**: evicts the page whose next reference is farthest in the future (offline). O(n log k) with precomputed next use positions and an indexed max heap.

## 3. Evaluation Setup
- **Traces**: 9 trace files (Belady Anomaly, Long Classic, LRU Bad, Zipf-like, Looping Local, FIFO Good, Mixed Workload, Adversarial FIFO, Adversarial LRU) plus a generated cyclic loop over k+1 pages
- **Cache sizes (k)**: 3, 4, 5, 8, 10, 12, 16
- **Metric**: competitive ratio = faults of the algorithm / faults of OPT
- **Randomized algorithms**: averaged over 30 runs with a fixed seed

## 4. Results and Analysis

### 4.1 Worst cases on the trace files

| Trace | k | OPT faults | FIFO | LRU | CLOCK | RAND | MARK | Observation |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Belady Anomaly | 4 | 6 | 1.67 | 1.33 | 1.67 | 1.13 | 1.23 | Belady's anomaly: FIFO and CLOCK get worse with more frames |
| Long Classic | 3 | 9 | 1.67 | 1.33 | 1.56 | 1.43 | 1.39 | FIFO worst; LRU closest to OPT among deterministic |
| LRU Bad | 3 | 14 | 1.29 | 1.29 | 1.29 | 1.23 | 1.23 | Recency gives no advantage here |
| Adversarial LRU | 12 | 26 | 2.69 | 2.69 | 2.69 | 1.36 | 1.72 | Worst file trace for FIFO, LRU and CLOCK; randomized algorithms lower |

### 4.2 Locality heavy traces (k = 5)

| Trace | k | OPT faults | FIFO | LRU | CLOCK | RAND | MARK | Observation |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Zipf-like | 5 | 7 | 1.29 | 1.14 | 1.29 | 1.18 | 1.09 | Marking closest to OPT |
| Looping Local | 5 | 4 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | All optimal |
| FIFO Good | 5 | 6 | 1.00 | 1.00 | 1.00 | 1.12 | 1.07 | FIFO, LRU and CLOCK optimal |

### 4.3 Worst case for deterministic algorithms

On a cyclic loop over k+1 pages, each request is for the page that FIFO, LRU and CLOCK have just evicted, so they fault on every request and their ratio approaches k. Randomized Marking stays far lower.

| Trace | k | OPT faults | FIFO | LRU | CLOCK | RAND | MARK | Observation |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Cyclic Loop | 4 | 253 | 3.95 | 3.95 | 3.95 | 1.59 | 2.07 | Worst case for deterministic algorithms |
| Cyclic Loop | 8 | 232 | 7.76 | 7.76 | 7.76 | 1.77 | 2.65 | Worst case for deterministic algorithms |
| Cyclic Loop | 16 | 228 | 14.91 | 14.91 | 14.91 | 1.81 | 3.19 | Worst case for deterministic algorithms |

### 4.4 Performance of the implementations

On 1,000,000 requests over 5,000 pages, the heap based OPT is 266× to 1141× faster than the version that scans ahead on each fault (k = 64 to 512), and the linked list LRU is 25× to 63× faster than the timestamp version, with identical fault counts (`results/benchmark.txt`).

## 5. Insights
- OPT cannot be achieved online because an adversary can always request the page an online algorithm has just evicted.
- On adversarial input the deterministic algorithms reach their bound of k, while Randomized Marking stays close to H_k, as theory predicts.
- With strong locality or a large cache, all online algorithms come close to OPT.
- FIFO and CLOCK show Belady's anomaly; LRU and OPT, being stack algorithms, cannot.

## 6. Conclusion
The measurements match the theory: deterministic algorithms are k-competitive and this bound is reached on a cyclic trace, while randomized marking is far more robust. LRU is the best deterministic choice on traces with locality, and efficient data structures make exact OPT practical as a baseline on large traces.

## References
- Sleator, D. and Tarjan, R. (1985). Amortized Efficiency of List Update and Paging Rules.
- Fiat, A. et al. (1991). Competitive Paging Algorithms.
- Antoniadis et al. (2020). Online Metric Algorithms with Untrusted Predictions.
- Anand et al. (2022). Online Algorithms with Multiple Predictions.
