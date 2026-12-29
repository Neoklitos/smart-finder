# File Catalogue Benchmark

## Setup

- Windows 11
- GCC 16.2.0
- Release build
- QueryPerformanceCounter for timing
- Generated filenames distributed across 100 directories

## Results

All times are in milliseconds.

| Files | Dynamic | Preallocated | Get ID | Get record | Update | Remove | Reinsert | Remove dir |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 0.4884 | 0.5918 | 0.2328 | 0.0076 | 0.0162 | 0.5360 | 0.4462 | 0.0098 |
| 10,000 | 8.6522 | 3.9683 | 4.0850 | 0.0477 | 0.1152 | 7.8118 | 6.4385 | 0.1506 |
| 100,000 | 49.6626 | 30.8626 | 31.0593 | 0.3869 | 0.8546 | 45.2904 | 31.5925 | 0.7822 |
| 1,000,000 | 541.9625 | 364.5565 | 333.3103 | 7.3947 | 14.1512 | 432.0655 | 427.1577 | 9.2635 |

## Observations

- Preallocation reduces insertion time by around 32.7% at one million files.
- Composite key lookups are slower than directory catalogue lookups.
- Retrieving and updating records directly by ID is efficient.
- Removing 10,000 files belonging to one directory from a catalogue of
  one million files takes approximately 9.26 ms.
- The linear scan approach is sufficient for the current stage.

These results represent a single run of in-memory operations using
generated filenames. Filesystem performance and memory consumption
are not measured.