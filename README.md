# wavequery: a C++17 waveform query engine

A small command-line tool that loads a **VCD (Value Change Dump)** file, the standard waveform
format written by Verilog/SystemVerilog simulators, into an in-memory database and answers
debug-style questions about it: *what was this signal at time T? when did A and B both hold?
how many clock edges happened?*

It is a learning project inspired by simulation debug workflows. It is **not** a simulator and
supports only a subset of VCD (scalars and binary vectors up to 64 bits; real values are ignored).

## Features
- Streaming VCD parser (scopes, `$var` declarations, timestamps, scalar and vector changes, x/z values)
- Compact per-signal storage: sorted `times[]` / `values[]` arrays, only real transitions kept
- `valueAt` in **O(log n)** (binary search), `changesInRange` in **O(log n + k)**
- `whenBoth`: intervals where `A==x AND B==y`, via a single **O(n + m)** merge of two change lists
- Multithreaded rising-edge counting across all signals (`std::thread`, atomic work counter)
- Synthetic VCD generator for large-data benchmarks
- Unit tests, CMake build, no external dependencies

## Build
```
mkdir build && cd build
cmake .. && make
./tests            # run unit tests
```
(or without CMake: `g++ -std=c++17 -O2 -pthread src/vcd.cpp src/query.cpp src/main.cpp -o wavequery`)

## Usage
```
./vcdgen 200 200000 > big.vcd        # 200 signals, 200k time steps (~20 MB, ~2M changes)
./wavequery big.vcd info
./wavequery big.vcd value cnt7 1000
./wavequery big.vcd changes cnt7 0 100
./wavequery big.vcd edges clk
./wavequery big.vcd when clk 1 sig1 1
./wavequery big.vcd bench
```

## Design notes
| Query | Approach | Complexity |
|---|---|---|
| value at time | binary search (`upper_bound`) | O(log n) |
| changes in range | two binary searches | O(log n + k) |
| A==x AND B==y | merge of two sorted change lists | O(n + m) |
| rising edges, all signals | threads pull signal indices from an atomic counter | O(total / threads) |

Known limitations: VCD times are assumed to be non-decreasing; values wider than 64 bits keep only
the low 64 bits; the whole file is loaded into memory.

## Ideas to extend
- Memory-map the file / parse in parallel chunks
- Qt GUI viewer that draws the waveforms
- Bit-slice and expression queries (e.g. `cnt[3:0] == 5`)
- Benchmark on larger files and profile memory usage
