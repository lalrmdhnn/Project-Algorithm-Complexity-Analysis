# Comparison of Recursive and Iterative Quick Sort for Sorting Daily Weather Data

**Course:** CAK2BAB2 Analysis of Algorithm Complexity, Odd Semester 2026/2027
**Group members:** 
	Hilal Ramadhan - 103012540004
	Muhammad Hammam Misbah - 103012500383
	Steve Nathaniel Fritz Wilson -  103012540023
**Source code:** https://github.com/lalrmdhnn/Project-Algorithm-Complexity-Analysis.git

## 1. Problem description
Weather agencies such as BMKG record temperature and rainfall every day. Sorting these records is the basis for ranking the hottest or wettest days, finding extremes, and computing medians and percentiles. Weather data often arrives in time order and temperatures change smoothly, so the data is frequently already sorted or nearly sorted. This is exactly the situation in which Quick Sort's behavior depends strongly on its implementation. The project sorts the temperature column (`Temperature (C)`, 96,453 hourly records) of the Kaggle Weather Dataset with two versions of Quick Sort and compares their efficiency.

## 2. Algorithms
Both versions use the Lomuto partition with the **last element as pivot**, so they perform identical work and differ only in how subproblems are managed.

**Recursive:**
```
QS(A, lo, hi): if lo < hi: p = Partition(A, lo, hi); QS(A, lo, p-1); QS(A, p+1, hi)
```
**Iterative (explicit stack):**
```
push (0, n-1)
while stack not empty: (lo,hi) = pop; p = Partition(A, lo, hi)
    push (lo,p-1) if it has ≥2 elements; push (p+1,hi) if it has ≥2 elements
```

**Theory.** Partition costs Θ(n). Balanced splits give T(n) = 2T(n/2) + Θ(n) = Θ(n log n) (best/average case). With the last element as pivot, sorted or reverse-sorted input always yields a split of 0 and n−1, so T(n) = T(n−1) + Θ(n) = Θ(n²) (worst case). Recursion depth is O(log n) on average but n in the worst case; the iterative version moves this memory from the call stack to a heap-allocated stack.

## 3. Experiment setup
- Language C++17, compiled with `g++ -O2`; time measured with `std::chrono::steady_clock`
- Input sizes: 10, 100, 500, 1000, 2000, …, 10000; each point is the mean of 5 runs on a fresh copy of the same input
- Scenarios: random, already sorted, reverse sorted, nearly sorted (sorted, then 1% or 5% of n random swaps)
- Besides time, the program counts key comparisons and the maximum recursion depth / stack size, which are noise-free evidence of complexity
- Complexity class estimated from the slope of log(measure) vs log(n) for n ≥ 500

## 4. Results
Measured on the Kaggle `weatherHistory.csv` (`Temperature (C)`; 96,453 rows, 7,574 distinct values). Time exponent and comparison exponent are the log-log slopes for n ≥ 500.

![overview](graphs/overview.png)
Individual graphs: `graphs/random.png`, `sorted.png`, `reversed.png`, `nearly_sorted_1.png`, `nearly_sorted_5.png`.

| Scenario | Algorithm | Time exp. | Comparison exp. | Class | Comparisons (n=10000) | Max depth (n=10000) | Time (ms, n=10000) |
|---|---|---|---|---|---|---|---|
| random | recursive | 1.23 | 1.18 | O(n log n) | 181,476 | 43 | 0.67 |
| random | iterative | 1.28 | 1.18 | O(n log n) | 181,476 | 19 | 0.70 |
| sorted | recursive | 2.03 | 2.00 | O(n²) | 49,995,000 | 9,999 | 49.8 |
| sorted | iterative | 2.03 | 2.00 | O(n²) | 49,995,000 | 1 | 50.6 |
| reversed | recursive | 1.85 | 1.83 | O(n²) | 27,039,835 | 5,212 | 24.5 |
| reversed | iterative | 1.87 | 1.83 | O(n²) | 27,039,835 | 559 | 25.4 |
| nearly sorted 1% | recursive | 0.98 | 0.98 | ≈ O(n log n) | 1,296,661 | 342 | 1.39 |
| nearly sorted 1% | iterative | 0.99 | 0.98 | ≈ O(n log n) | 1,296,661 | 167 | 1.29 |
| nearly sorted 5% | recursive | 1.04 | 0.99 | O(n log n) | 454,567 | 139 | 0.70 |
| nearly sorted 5% | iterative | 1.06 | 0.99 | O(n log n) | 454,567 | 61 | 0.62 |

Bonus: with median-of-three pivot (`--pivot median3`) at n = 10,000, sorted input needs only 125,769 comparisons (0.26 ms) and reversed input 225,083 (0.41 ms), i.e. the worst case disappears.

(An exponent slightly above 1 is expected for n log n because log n grows with n. Time exponents are noisier than comparison exponents; the nearly-sorted exponents fall near 1 because the runs are dominated by constant-size effects at small n, so the absolute numbers at n = 10,000 are more informative there.)

## 5. Comparative analysis
1. **Same complexity class.** In every scenario both versions have the same class: Θ(n log n) on random data and Θ(n²) on sorted data. Comparison counts are exactly identical, since both execute the same partitions. Replacing recursion with an explicit stack changes constant factors and memory placement, not the asymptotic class.
2. **Input order matters far more than the version.** At n = 10,000, an already sorted array needs about 50 million comparisons and ~50 ms, versus ~181 thousand comparisons and ~0.7 ms for random data: roughly 275× more comparisons and 70× more time, and the gap keeps growing with n. Weather records are stored in time order, so a naive last-element pivot can hit this case in practice.
3. **Reverse sorted is milder than sorted here.** The result is still quadratic (exponent 1.83), but with about half the comparisons of the sorted case. The dataset contains many repeated temperature values (7,574 distinct values in 96,453 rows), and ties produce somewhat more balanced splits, which shortens the recursion depth to 5,212 instead of ~10,000.
4. **Nearly sorted data.** Random swaps quickly break the worst case, because the swapped elements act as pivots that split the array. Even so, 1% swaps cost about 7× more comparisons than random input (1.30 M vs 0.18 M) and give a deeper recursion (342 vs 43), so the slowdown is gradual: the closer the data is to sorted, the worse.
5. **Stack depth: the clearest difference.** The recursive version reaches depth ≈ n on sorted data (9,999 frames at n = 10,000) and would overflow the call stack for large inputs (in Python, the default limit is only 1,000). The iterative version reaches a stack size of just 1 on sorted data, and is shallower in all other scenarios (e.g. 19 vs 43 on random data) because it never pushes ranges with fewer than two elements. Its stack can still grow to O(n) on other inputs unless the smaller partition is processed first.
6. **Running time.** The two versions have nearly identical running times (differences of a few percent in either direction, within measurement noise), so neither is consistently faster; the choice between them is about robustness, not speed.
7. **Duplicates.** Lomuto partitioning with `<=` degrades towards O(n²) when many keys are equal; a 3-way partition would handle repeated temperatures better.
8. **Avoiding the worst case.** Median-of-three pivoting makes sorted and reversed input as cheap as random input (see Section 4), which is the practical fix for time-ordered weather data.

## 6. Conclusion
Both versions are Θ(n log n) on average and Θ(n²) in the worst case, so the choice between them is about robustness rather than speed: the iterative version avoids deep recursion. More importantly, pivot selection must account for the sorted or nearly sorted data typical of time-ordered weather records.

## 7. Source code
[⟨GitHub link⟩](https://github.com/lalrmdhnn/Project-Algorithm-Complexity-Analysis.git)


## 8. References
- Cormen, T. H., Leiserson, C. E., Rivest, R. L., Stein, C. *Introduction to Algorithms*, 4th ed., MIT Press, 2022 (Chapter 7, Quicksort).
- Sedgewick, R., Wayne, K. *Algorithms*, 4th ed., Addison-Wesley, 2011.
- Kaggle. *Weather Dataset* (muthuj7). https://www.kaggle.com/datasets/muthuj7/weather-dataset
- BMKG. *Data Online*. https://dataonline.bmkg.go.id
