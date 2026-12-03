# Local benchmark record

Recorded 2026-12-03 using Apple Clang, C++17, `-O2`, on the development Mac.
Command: `make clean && make perf`. Numbers are illustrative local CPU measurements,
not portable speed guarantees. This is not a GPU benchmark.

| Outputs | IR nodes before | Unique IR nodes after | Optimization (µs) | Raw evaluation (µs/sample) | Optimized evaluation (µs/sample) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 16 | 144 | 3 | 26.375 | 22.1601 | 10.2170 |
| 64 | 576 | 3 | 71.792 | 81.1296 | 47.0799 |
| 256 | 2304 | 3 | 233.250 | 355.6760 | 203.2460 |

Each output repeats `((a and b) or (a and b)) and '1'`. Simplification leaves
`a and b`; structural interning shares that expression and its two variable nodes
across all outputs. Output bindings are not counted as expression nodes.
This workload intentionally stresses redundancy and is not representative of all
circuits. Exhaustive evaluation of all four input combinations precedes timing.
Evaluation times are arithmetic means over 1,000 samples; optimization is timed once.
They include topological ordering, maps, allocations, and interpreter overhead.
No claims about compiled simulator speed, GPU kernels, or real workloads follow from
these numbers. Use repeated runs and a wider workload suite for performance research.
