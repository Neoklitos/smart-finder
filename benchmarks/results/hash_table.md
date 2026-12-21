# Hash Table Benchmark

## Configuration

- Language: C17
- Compiler: GCC 16.2.0
- Build type: Release
- Platform: Windows 11 (MSYS2 UCRT64)
- Timer: QueryPerformanceCounter

## Implementation

- FNV-1a 64-bit hashing
- Open addressing with linear probing
- Maximum load factor of 70%
- Capacity doubling
- Deleted-slot reuse and same-capacity rehashing
- Independent string ownership

## Results

All times are in milliseconds.

| Entries | Capacity | Load (%) | Dynamic insert | Preallocated insert | Lookup hit | Lookup miss | Remove |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 2,048 | 48.83 | 0.1166 | 0.0468 | 0.0146 | 0.0196 | 0.0289 |
| 10,000 | 16,384 | 61.04 | 1.0153 | 0.4410 | 0.2460 | 0.3535 | 0.3298 |
| 100,000 | 262,144 | 38.15 | 18.3374 | 8.6738 | 2.5829 | 2.3463 | 4.4940 |
| 1,000,000 | 2,097,152 | 47.68 | 253.1226 | 148.1114 | 68.5037 | 81.6297 | 79.4579 |

## Observations

- Preallocation reduced insertion time by approximately 41.5% for one million entries.
- One million successful lookups took approximately 68.5 ms.
- The final load factors remained below the configured threshold.
- Performance is sufficient for the initial implementation.

The results are from a single run using generated keys. Key generation was excluded from the measured times. Lookup and removal were measured on the preallocated table. Further testing with real file paths and deletion-heavy workloads will be considered during optimization.