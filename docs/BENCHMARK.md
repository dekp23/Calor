# Benchmark: segment tree vs linear scan vs indexed SQLite

**Result:** on a Raspberry Pi 5, the segment tree answers a date-range query in about 0.4 to 2.2 µs whether the history is 1,000 or 1,000,000 days long. Over that span the linear scan slows down about 3,000× and SQLite about 900×. For short ranges, up to about 250 days, a plain scan of a contiguous array is faster. SQLite was the slowest of the three at every range length and size measured.

Measured 2026-12-01 on a Raspberry Pi 5 (Cortex-A76 @ 2.4 GHz, Release build). Raw output: [`bench/results-pi5.txt`](../bench/results-pi5.txt), CSV: [`bench/results-pi5.csv`](../bench/results-pi5.csv). An earlier run on a 2-core cloud VM is kept for comparison at the end.

## What is compared

Each query returns, over days `[l, r]`, the count of logged days and the sum, min and max of all 9 tracked nutrients (27 aggregates).

| Method | How it answers | Cost per query |
| --- | --- | --- |
| Linear scan | Loops over `[l, r]` in a contiguous array of daily totals | O(range length) |
| Indexed SQLite | `SELECT COUNT(*), TOTAL(..), MIN(..), MAX(..) FROM daily WHERE day BETWEEN ? AND ?` on an in-memory table with `day` as the primary key | O(log n + range length) |
| Segment tree | `SegmentTree::query(l, r)` | O(k log n) |

Data is synthetic: about 90% of days logged, calories drawn from a normal distribution around 2,200. Every tree and SQLite answer in a 200-query sample per test is checked against the linear scan; the run reported 0 mismatches. Each time is the median of 5 timed passes.

## Query time by range length

![Range-query time by range length, Raspberry Pi 5](benchmark-crossover.png)

At 100,000 days indexed:

| Range length (days) | Linear scan | Segment tree | Faster | Indexed SQLite |
| ---: | ---: | ---: | --- | ---: |
| 7 | 82 ns | 676 ns | Scan, 8.3× | 13.4 µs |
| 30 | 255 ns | 1.1 µs | Scan, 4.2× | 45.5 µs |
| 90 | 650 ns | 1.3 µs | Scan, 2.0× | 129 µs |
| 180 | 1.1 µs | 1.4 µs | Scan, 1.3× | 254 µs |
| 365 | 1.9 µs | 1.5 µs | Tree, 1.3× | 511 µs |
| 1,825 (5 years) | 8.1 µs | 1.6 µs | Tree, 5.1× | 2.5 ms |
| 3,650 (10 years) | 16.3 µs | 1.7 µs | Tree, 9.7× | 5.1 ms |
| 36,500 (100 years) | 149 µs | 1.8 µs | Tree, 85× | 50.7 ms |

The crossover is between 180 and 365 days, about 250 days by interpolation. The tree's time barely moves across a 5,000× change in range length (0.68 to 1.76 µs from 7 to 36,500 days).

## Query time as history grows

![Random-range query time as history grows, Raspberry Pi 5](benchmark-scaling.png)

Random ranges (both ends uniform, so the mean length is a third of the history):

| Days of history | Linear scan | Indexed SQLite | Segment tree | Tree build | Tree memory |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1,000 | 599 ns | 495 µs | 385 ns | 0.2 ms | 0.4 MB |
| 10,000 | 6.8 µs | 4.3 ms | 747 ns | 3.9 ms | 6.9 MB |
| 100,000 | 137 µs | 36.8 ms | 1.4 µs | 35 ms | 55 MB |
| 1,000,000 | 1.80 ms | 451 ms | 2.2 µs | 282 ms | 440 MB |

From 1,000 to 1,000,000 days the scan grows 3,005×, SQLite 912× and the tree 5.7×. At 1,000,000 days the tree is 817× faster than the scan and about 205,000× faster than SQLite.

30-day windows: the scan is 2.8× to 4.8× faster than the tree at every size (344 ns vs 954 ns at 1,000,000 days); SQLite takes about 45 µs.

Point updates (editing one day's totals): segment tree 229 ns at 1,000 days to 2.2 µs at 1,000,000 days, growing with log n; SQLite `INSERT OR REPLACE` 2.5 to 3.3 µs. The array updates in O(1).

## Honest caveats

- **Realistic sizes are small.** Ten years of logging is about 3,650 days. At that size every method answers in well under a millisecond, so a single user would not notice the difference. The tree's advantage is asymptotic; the 100,000 and 1,000,000-day runs exist to show the growth rates, not a real workload.
- **Short windows favor the scan.** The most common chart request (the last 7 or 30 days) is faster with a scan, because 30 contiguous rows fit in cache and the tree pays for about 2 log n node visits. The tree wins for year and all-time summaries, rolling averages over long histories, and best/worst-day lookups.
- **SQLite is doing generic work.** It computes 27 aggregate functions through its bytecode engine row by row. Asking for fewer columns would make it faster, but its cost still grows with range length. It remains the right place to *store* data; the tree is an index on top of it.
- **Memory is the tree's cost.** Each node holds 3 doubles per nutrient plus a count, about 220 bytes with 9 nutrients, and the tree has about 2n nodes (n rounded up to a power of two). That is 440 MB at 1,000,000 days, but under 2 MB for any realistic history.
- **Precision of the slowest points.** Each pass has a time budget, so the slowest SQLite configurations ran only 16 to 48 queries per pass (the `ops` column in the raw output); those means are less precise than the 2,000-query ones.

## Comparison with the cloud VM

The same benchmark on a 2-core cloud VM (Intel Xeon @ 2.10 GHz, 2026-11-13) shows the same shape: tree growth 5.2× from 1,000 to 1,000,000 days, a crossover near 180 days, and SQLite slowest everywhere. In absolute terms on random ranges, the Pi's segment tree was 1.1 to 1.8× slower than the VM's, its scan between 0.9× and 1.5× the VM's time, and its SQLite about 2× slower. Raw output: [`bench/results-x86-container.txt`](../bench/results-x86-container.txt); charts: [`benchmark-crossover-x86.png`](benchmark-crossover-x86.png), [`benchmark-scaling-x86.png`](benchmark-scaling-x86.png).

## Reproduce

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target benchmark -j
sudo systemctl stop calor   # optional, for the cleanest numbers
./build-release/benchmark --repeats 5 --budget-ms 3000 --csv bench/results-pi5.csv | tee bench/results-pi5.txt
sudo systemctl start calor
python3 bench/plot.py bench/results-pi5.csv docs/ "" "Raspberry Pi 5"
```

On a Pi with less than 2 GB of RAM, drop the largest size: `--sizes 1000,10000,100000`.
