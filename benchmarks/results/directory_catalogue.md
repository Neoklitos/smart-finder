# Directory Catalogue Benchmark

## Setup

- Windows 11
- GCC 16.2.0
- Release build
- QueryPerformanceCounter for timing
- Generated directory paths

## Results

All times are in milliseconds.

| Directories | Dynamic | Preallocated | Get ID | Get path | Remove | Reinsert |
|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 0.2954 | 0.1946 | 0.0419 | 0.0028 | 0.1423 | 0.2223 |
| 10,000 | 2.1627 | 1.3173 | 0.4848 | 0.0309 | 2.4801 | 3.8077 |
| 100,000 | 41.1155 | 19.7689 | 10.1347 | 0.2361 | 18.1576 | 26.9216 |
| 1,000,000 | 348.5490 | 210.9545 | 101.0779 | 2.0660 | 322.5119 | 305.3070 |

## Observations

- Preallocation reduces insertion time by around 39.5% at one million directories.
- Retrieving a path by ID is significantly faster than looking up an ID by path.
- Deleted directory IDs can be reused efficiently.
- Performance is sufficient for the current stage of development.

These results measure in-memory operations using generated paths.
Filesystem scanning and memory consumption are not measured.