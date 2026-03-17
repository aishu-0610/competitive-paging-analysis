### Table 1: Worst Observed Competitive Ratios (higher = worse than OPT)

| Trace            | k  | FIFO  | LRU   | RAND  | ENHANCED | Note                              |
|------------------|----|-------|-------|-------|----------|-----------------------------------|
| Belady Anomaly   | 4  | 1.67  | 1.33  | 1.16  | 1.17     | Classic Belady anomaly visible    |
| Long Classic     | 3  | 1.67  | 1.33  | 1.50  | 1.33     | FIFO performs worst               |
| LRU Bad          | 3  | 1.29  | 1.29  | 1.23  | 1.25     | Adversarial for recency-based algos |

### Table 2: Best Cases – Locality-Heavy Traces (k=5)

| Trace         | OPT faults | FIFO ratio | LRU ratio | RAND ratio | ENHANCED ratio | Note                     |
|---------------|------------|------------|-----------|------------|----------------|--------------------------|
| Zipf-like     | 7          | 1.29       | 1.14      | 1.18       | 1.14           | LRU very close to OPT    |
| Looping Local | 4          | 1.00       | 1.00      | 1.00       | 1.00           | All optimal at k=5       |