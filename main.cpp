// Recursive vs Iterative Quick Sort on daily weather data
// CAK2BAB2 - Analysis of Algorithm Complexity
//
// Build:  g++ -O2 -std=c++17 main.cpp -o qs_bench
// Run:    ./qs_bench --csv weatherHistory.csv
//         ./qs_bench --demo
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

// One weather record: the sort key (temperature or rainfall) + original row id.
struct Rec { double v; int id; };

enum class Pivot { Last, Median3 };

struct Stats {
    long long cmp = 0;   // key comparisons in partition
    int maxDepth = 0;    // recursion depth (recursive) / max stack size (iterative)
};

// ---------------------------------------------------------------- partition
// Lomuto partition. Pivot = last element (or median-of-three moved to the end).
template <bool COUNT>
static int partition(vector<Rec>& a, int lo, int hi, Pivot pv, Stats* st) {
    if (pv == Pivot::Median3) {
        int mid = lo + (hi - lo) / 2;
        if (a[mid].v < a[lo].v) swap(a[mid], a[lo]);
        if (a[hi].v  < a[lo].v) swap(a[hi],  a[lo]);
        if (a[mid].v < a[hi].v) swap(a[mid], a[hi]);   // median now at a[hi]
    }
    double pivot = a[hi].v;
    int i = lo - 1;
    for (int j = lo; j < hi; ++j) {
        if constexpr (COUNT) ++st->cmp;
        if (a[j].v <= pivot) { ++i; swap(a[i], a[j]); }
    }
    swap(a[i + 1], a[hi]);
    return i + 1;
}

// ---------------------------------------------------------------- recursive
template <bool COUNT>
static void qsRecursive(vector<Rec>& a, int lo, int hi, Pivot pv, Stats* st, int depth) {
    if (lo >= hi) return;
    if constexpr (COUNT) st->maxDepth = max(st->maxDepth, depth);
    int p = partition<COUNT>(a, lo, hi, pv, st);
    qsRecursive<COUNT>(a, lo, p - 1, pv, st, depth + 1);
    qsRecursive<COUNT>(a, p + 1, hi, pv, st, depth + 1);
}

// ---------------------------------------------------------------- iterative
// Same partition, but the call stack is replaced by an explicit stack of (lo, hi).
template <bool COUNT>
static void qsIterative(vector<Rec>& a, Pivot pv, Stats* st) {
    int n = (int)a.size();
    if (n < 2) return;
    vector<pair<int, int>> stack;
    stack.reserve(64);
    stack.push_back({0, n - 1});
    while (!stack.empty()) {
        if constexpr (COUNT) st->maxDepth = max(st->maxDepth, (int)stack.size());
        auto [lo, hi] = stack.back();
        stack.pop_back();
        int p = partition<COUNT>(a, lo, hi, pv, st);
        if (lo < p - 1) stack.push_back({lo, p - 1});
        if (p + 1 < hi) stack.push_back({p + 1, hi});
    }
}

// ---------------------------------------------------------------- data
static vector<Rec> loadCsv(const string& path, const string& column) {
    ifstream f(path);
    vector<Rec> out;
    if (!f) return out;
    string line;
    getline(f, line);
    if (line.size() >= 3 && (unsigned char)line[0] == 0xEF) line = line.substr(3);  // BOM
    auto split = [](const string& s, size_t maxFields) {
        vector<string> r; string cur; istringstream ss(s);
        while (r.size() < maxFields && getline(ss, cur, ',')) r.push_back(cur);
        return r;
    };
    auto header = split(line, 1000);
    int col = -1;
    for (size_t i = 0; i < header.size(); ++i) {
        string h = header[i];
        while (!h.empty() && (h.back() == '\r' || h.back() == ' ')) h.pop_back();
        if (h == column) col = (int)i;
    }
    if (col < 0) { cerr << "Column '" << column << "' not found.\n"; return out; }
    int id = 0;
    while (getline(f, line)) {
        auto fl = split(line, col + 1);
        if ((int)fl.size() <= col) continue;
        try { out.push_back({stod(fl[col]), id++}); } catch (...) {}
    }
    return out;
}

// Fallback when the Kaggle file is not present: synthetic hourly temperatures
// (seasonal + daily cycle + noise) so the program always runs.
static vector<Rec> syntheticData(int n) {
    mt19937 rng(7);
    normal_distribution<double> noise(0.0, 3.0);
    vector<Rec> out;
    for (int i = 0; i < n; ++i) {
        double t = 12 + 10 * sin(2 * M_PI * i / (24.0 * 365)) + 6 * sin(2 * M_PI * i / 24.0) + noise(rng);
        out.push_back({round(t * 1e6) / 1e6, i});
    }
    return out;
}

static bool isSorted(const vector<Rec>& a) {
    for (size_t i = 1; i < a.size(); ++i) if (a[i - 1].v > a[i].v) return false;
    return true;
}

// Builds the four test scenarios from the first n records.
static vector<Rec> makeScenario(const string& name, vector<Rec> base) {
    mt19937 rng(12345);
    auto byVal = [](const Rec& x, const Rec& y) { return x.v < y.v; };
    if (name == "random") shuffle(base.begin(), base.end(), rng);
    else if (name == "sorted") sort(base.begin(), base.end(), byVal);
    else if (name == "reversed") { sort(base.begin(), base.end(), byVal); reverse(base.begin(), base.end()); }
    else if (name.rfind("nearly_sorted_", 0) == 0) {          // sorted + p% random swaps
        sort(base.begin(), base.end(), byVal);
        int pct = atoi(name.substr(14).c_str());               // e.g. nearly_sorted_5 -> 5%
        int n = (int)base.size(), swaps = max(1, n * pct / 100);
        uniform_int_distribution<int> d(0, n - 1);
        for (int k = 0; k < swaps; ++k) swap(base[d(rng)], base[d(rng)]);
    }
    return base;
}

// ---------------------------------------------------------------- main
static void demo(const vector<Rec>& data, Pivot pv) {
    vector<Rec> s(data.begin(), data.begin() + min<size_t>(12, data.size()));
    auto show = [](const char* t, const vector<Rec>& v) {
        cout << t; for (auto& r : v) cout << r.v << " "; cout << "\n";
    };
    show("Original      : ", s);
    auto a = s, b = s;
    qsRecursive<false>(a, 0, (int)a.size() - 1, pv, nullptr, 1);
    qsIterative<false>(b, pv, nullptr);
    show("Recursive     : ", a);
    show("Iterative     : ", b);
}

int main(int argc, char** argv) {
    string csv = "weatherHistory.csv", column = "Temperature (C)", outFile = "results.csv";
    Pivot pv = Pivot::Last;
    int reps = 5;
    bool demoMode = false;
    vector<int> sizes = {10, 100, 500, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000};

    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        auto next = [&]() { return i + 1 < argc ? string(argv[++i]) : string(); };
        if (a == "--csv") csv = next();
        else if (a == "--column") column = next();
        else if (a == "--out") outFile = next();
        else if (a == "--reps") reps = atoi(next().c_str());
        else if (a == "--pivot") pv = (next() == "median3") ? Pivot::Median3 : Pivot::Last;
        else if (a == "--demo") demoMode = true;
        else if (a == "--sizes") {
            sizes.clear(); stringstream ss(next()); string tok;
            while (getline(ss, tok, ',')) sizes.push_back(atoi(tok.c_str()));
        }
    }

    vector<Rec> data = loadCsv(csv, column);
    if (data.empty()) {
        cerr << "Could not load '" << csv << "' -> using synthetic weather data instead.\n";
        data = syntheticData(96453);
    } else {
        cerr << "Loaded " << data.size() << " rows from " << csv << " (column: " << column << ")\n";
    }
    if (demoMode) { demo(data, pv); return 0; }

    ofstream out(outFile);
    out << "scenario,n,algorithm,time_ms,comparisons,max_depth\n";
    const vector<string> scenarios = {"random", "sorted", "reversed", "nearly_sorted_1", "nearly_sorted_5"};
    cerr << "Pivot: " << (pv == Pivot::Last ? "last element" : "median-of-three") << ", reps=" << reps << "\n";

    for (const auto& sc : scenarios) {
        for (int n : sizes) {
            if (n > (int)data.size()) continue;
            vector<Rec> base(data.begin(), data.begin() + n);
            vector<Rec> input = makeScenario(sc, base);

            for (int algo = 0; algo < 2; ++algo) {
                const char* name = algo == 0 ? "recursive" : "iterative";
                // Recursion depth is ~n on sorted data: protect the call stack.
                if (algo == 0 && sc != "random" && n > 50000) {
                    cerr << "skip recursive " << sc << " n=" << n << " (stack overflow risk)\n";
                    continue;
                }
                double total = 0;
                for (int r = 0; r < reps; ++r) {
                    vector<Rec> work = input;                    // fresh copy, not timed
                    auto t0 = Clock::now();
                    if (algo == 0) qsRecursive<false>(work, 0, n - 1, pv, nullptr, 1);
                    else           qsIterative<false>(work, pv, nullptr);
                    auto t1 = Clock::now();
                    total += chrono::duration<double, milli>(t1 - t0).count();
                    if (!isSorted(work)) { cerr << "BUG: " << name << " failed to sort!\n"; return 1; }
                }
                // Separate, untimed pass to count comparisons and depth.
                Stats st; vector<Rec> work = input;
                if (algo == 0) qsRecursive<true>(work, 0, n - 1, pv, &st, 1);
                else           qsIterative<true>(work, pv, &st);

                out << sc << "," << n << "," << name << "," << total / reps << ","
                    << st.cmp << "," << st.maxDepth << "\n";
            }
        }
        cerr << "done: " << sc << "\n";
    }
    cerr << "Results written to " << outFile << "\n";
    return 0;
}
