### Table 1: Worst cases on the trace files (ratio = faults / OPT faults)

| Trace | k | OPT faults | FIFO | LRU | CLOCK | RAND | MARK | Observation |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Belady Anomaly | 4 | 6 | 1.67 | 1.33 | 1.67 | 1.13 | 1.23 | Belady's anomaly: FIFO and CLOCK get worse with more frames |
| Long Classic | 3 | 9 | 1.67 | 1.33 | 1.56 | 1.43 | 1.39 | FIFO worst; LRU closest to OPT among deterministic |
| LRU Bad | 3 | 14 | 1.29 | 1.29 | 1.29 | 1.23 | 1.23 | Recency gives no advantage here |
| Adversarial LRU | 12 | 26 | 2.69 | 2.69 | 2.69 | 1.36 | 1.72 | Worst file trace for FIFO, LRU and CLOCK; randomized algorithms lower |

### Table 2: Locality heavy traces (k = 5)

| Trace | k | OPT faults | FIFO | LRU | CLOCK | RAND | MARK | Observation |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Zipf-like | 5 | 7 | 1.29 | 1.14 | 1.29 | 1.18 | 1.09 | Marking closest to OPT |
| Looping Local | 5 | 4 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 | All optimal |
| FIFO Good | 5 | 6 | 1.00 | 1.00 | 1.00 | 1.12 | 1.07 | FIFO, LRU and CLOCK optimal |

### Table 3: Cyclic loop over k+1 pages

| Trace | k | OPT faults | FIFO | LRU | CLOCK | RAND | MARK | Observation |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Cyclic Loop | 4 | 253 | 3.95 | 3.95 | 3.95 | 1.59 | 2.07 | Worst case for deterministic algorithms |
| Cyclic Loop | 8 | 232 | 7.76 | 7.76 | 7.76 | 1.77 | 2.65 | Worst case for deterministic algorithms |
| Cyclic Loop | 16 | 228 | 14.91 | 14.91 | 14.91 | 1.81 | 3.19 | Worst case for deterministic algorithms |

RAND and MARK are averaged over 30 runs. Bounds: k for FIFO, LRU, CLOCK and RAND; 2·H_k for MARK. No measured ratio is above its bound.
