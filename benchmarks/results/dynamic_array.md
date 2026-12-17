# Dynamic array benchmark

## Environment

- OS: Windows 11
- Compiler: GCC 16.2.0
- Build: Release
- Element type: int (4 bytes)
- Timer: QueryPerformanceCounter

## Method

Compare appending to an array starting with capacity 1 against an array preallocated with enough space for all elements.

Each experiment is repeated 10 times, and the median execution time is recorded. Initial allocation and destruction are excluded from the measurements.

## Results

| Elements | Dynamic growth (ms) | Preallocated (ms) |
| ---: | ---: | ---: |
| 1,000 | 0.0094 | 0.0059 |
| 10,000 | 0.0649 | 0.0716 |
| 100,000 | 0.2490 | 0.2787 |
| 1,000,000 | 3.0138 | 2.0527 |
| 10,000,000 | 36.9438 | 23.4013 |

## Conclusion

Geometric growth scales well and provides sufficient performance for the current project requirements. Preallocation reduces append time for larger collections when the required capacity is known beforehand.

These results serve as an initial baseline for future optimisations. Hardware specifications were not recorded, and the experiments were run in a fixed order.