# Competitive Analysis of Online Paging Algorithms

## 1. Introduction
Modern operating systems must make page replacement decisions online without knowledge of future memory references. This project implements and compares classic online algorithms (FIFO, LRU, Randomized) against the offline optimal algorithm (OPT - Belady’s algorithm) using the competitive ratio metric.

**Project Goals:**
- Empirically validate theoretical bounds
- Demonstrate why OPT is impossible to achieve online
- Analyze performance under different workload patterns
- Propose and evaluate a small justified enhancement

## 2. Algorithms
- **FIFO**: Evicts the oldest page in memory.
- **LRU**: Evicts the page that has not been used for the longest time.
- **Randomized**: On a page fault, evicts a random page from current frames.
- **OPT (Belady)**: Evicts the page whose next reference is farthest in the future (offline).
- **Enhancement (LRU + Random Tie-breaker)**: When multiple pages have the same recency, choose randomly instead of arbitrarily. This reduces sensitivity to insertion order.

## 3. Evaluation Setup
- **Traces**: 7 traces including Belady Anomaly, Long Classic, LRU Bad, Zipf-like, Looping Local, FIFO Good, and Mixed Workload.
- **Cache sizes (k)**: 3, 4, 5, 8, 10, 12, 16
- **Metric**: Competitive Ratio = (faults of algorithm) / (faults of OPT)
- **Randomized**: Averaged over 30 runs

## 4. Results and Analysis

**Worst-case behavior (Belady Anomaly trace):**
- FIFO showed clear Belady’s anomaly with ratio **1.67** at k=4.
- LRU and ENHANCED performed better than FIFO in this case.

**Performance on locality-heavy traces:**
- On Zipf-like and Looping Local traces, LRU and ENHANCED reached near-optimal performance (ratio close to 1.0) even at small k.

**Effect of Enhancement:**
- The LRU with random tie-breaker showed slight improvement over standard LRU in several adversarial and mixed traces.

## 4. Results and Analysis

### 4.1 Worst-Case Behavior
Table 1 shows the highest competitive ratios observed across all traces and cache sizes.

### Table 1: Worst Observed Competitive Ratios
(Higher ratio = worse performance compared to OPT)

| Trace            | k   | FIFO   | LRU    | RAND   | ENHANCED | Observation                          |
|------------------|-----|--------|--------|--------|----------|--------------------------------------|
| Belady Anomaly   | 4   | 1.67   | 1.33   | 1.16   | 1.17     | Classic Belady's anomaly (FIFO worst)|
| Long Classic     | 3   | 1.67   | 1.33   | 1.50   | 1.33     | FIFO performs poorly                 |
| LRU Bad          | 3   | 1.29   | 1.29   | 1.23   | 1.25     | Adversarial trace for recency-based  |
| Zipf-like        | 3   | 1.67   | 1.22   | 1.49   | 1.22     | FIFO struggles even on locality      |

### 4.2 Best Cases on Locality-Heavy Traces
Table 2 highlights performance when workload has good locality (at k=5).

### Table 2: Best Cases on Locality-Heavy Traces (at k=5)

| Trace          | OPT Faults | FIFO Ratio | LRU Ratio | RAND Ratio | ENHANCED Ratio | Observation                     |
|----------------|------------|------------|-----------|------------|----------------|---------------------------------|
| Zipf-like      | 7          | 1.29       | 1.14      | 1.18       | 1.14           | LRU very close to OPT           |
| Looping Local  | 4          | 1.00       | 1.00      | 1.00       | 1.00           | All algorithms optimal          |
| FIFO Good      | 6          | 1.00       | 1.00      | 1.12       | 1.00           | FIFO and LRU perform perfectly  |

## 5. Insights
- OPT remains unbeatable online because an adversary can always force poor eviction choices.
- Online algorithms perform close to optimal when cache size is large or workload has strong locality.
- The small enhancement provides a simple way to reduce worst-case sensitivity without requiring future knowledge.

## 6. Conclusion
This project successfully demonstrated the strengths and weaknesses of common page replacement algorithms through empirical evaluation. The results validate that LRU is generally superior to FIFO for realistic workloads, while the proposed enhancement offers a modest but meaningful improvement.

## References (2020 onwards)
- Antoniadis et al. (2020). Online Metric Algorithms with Untrusted Predictions.
- Anand et al. (2022). Online Algorithms with Multiple Predictions.