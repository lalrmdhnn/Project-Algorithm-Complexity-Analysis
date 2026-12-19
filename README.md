# Quick Sort on Weather Data: Recursive vs Iterative (C++)

CAK2BAB2 Analysis of Algorithm Complexity, Odd Semester 2026/2027

## Files
- `main.cpp`   recursive + iterative (explicit stack) Quick Sort, data loader, benchmark
- `plot.py`    graphs, complexity estimates (log-log slope), `dashboard.html`
- `results.csv`, `summary.csv`, `graphs/`   sample output (real Kaggle weatherHistory.csv, Temperature (C))
- `REPORT.md`  report draft

## Run with the real dataset
1. Download `weatherHistory.csv` from https://www.kaggle.com/datasets/muthuj7/weather-dataset
2. Build and run (put the CSV next to `main.cpp`):
```
g++ -O2 -std=c++17 main.cpp -o qs_bench
./qs_bench --csv weatherHistory.csv            # writes results.csv
python plot.py                                  # needs pandas, matplotlib, numpy
```
Windows: `g++ -O2 -std=c++17 main.cpp -o qs_bench.exe` then `qs_bench.exe --csv weatherHistory.csv`.

## Options
| flag | meaning | default |
|---|---|---|
| `--csv FILE` | input file (falls back to synthetic data if missing) | weatherHistory.csv |
| `--column NAME` | sort key column | `Temperature (C)` |
| `--sizes a,b,c` | input sizes | 10,100,500,1000,2000..10000 |
| `--reps N` | runs averaged per point | 5 |
| `--pivot last\|median3` | pivot rule | last |
| `--demo` | print a small before/after example | |

Other numeric columns work too, e.g. `--column "Humidity"`. The Kaggle file has no rainfall amount column; BMKG Data Online does, so export a CSV there and pass its column name to sort by rainfall.
Set `--pivot median3` and rerun to show how the worst case is avoided (bonus experiment).

## Scenarios per input size
random (average case), sorted, reversed, nearly sorted (1% and 5% random swaps).
Both algorithms use the same Lomuto `partition` and receive identical input copies; every result is checked for correct sorting.
