"""Reads results.csv (from qs_bench) -> graphs, complexity estimates, dashboard.html
Usage: python plot.py [results.csv]    (needs: pip install pandas matplotlib numpy)"""
import sys, base64, os
import numpy as np, pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

src = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
df = pd.read_csv(src)
os.makedirs("graphs", exist_ok=True)
scenarios = ["random", "sorted", "reversed", "nearly_sorted_1", "nearly_sorted_5"]
titles = {"random": "Random order (average case)", "sorted": "Already sorted (worst case)",
          "reversed": "Reverse sorted (worst case)", "nearly_sorted_1": "Nearly sorted (1% random swaps)",
          "nearly_sorted_5": "Nearly sorted (5% random swaps)"}
colors = {"recursive": "#d62728", "iterative": "#1f77b4"}

def slope(n, y):
    """Empirical exponent k in y ~ n^k (log-log least squares, n >= 500)."""
    m = n >= 500
    return np.polyfit(np.log(n[m]), np.log(y[m]), 1)[0]

def classify(k):
    return "O(n log n)" if k < 1.5 else "O(n^2)"

rows, images = [], []
for sc in scenarios:
    d = df[df.scenario == sc]
    fig, ax = plt.subplots(1, 3, figsize=(17, 4.6))
    for algo in ["recursive", "iterative"]:
        a = d[d.algorithm == algo].sort_values("n")
        ax[0].plot(a.n, a.time_ms, "o-", color=colors[algo], label=algo)
        ax[1].loglog(a.n, a.time_ms, "o-", color=colors[algo], label=algo)
        ax[2].plot(a.n, a.comparisons, "o-", color=colors[algo], label=algo)
        k_t, k_c = slope(a.n.values, a.time_ms.values), slope(a.n.values, a.comparisons.values.astype(float))
        rows.append(dict(scenario=sc, algorithm=algo, time_exponent=round(k_t, 2),
                         comparisons_exponent=round(k_c, 2), class_by_comparisons=classify(k_c),
                         max_depth_at_largest_n=int(a.max_depth.iloc[-1]),
                         time_ms_at_largest_n=round(a.time_ms.iloc[-1], 4)))
    # reference curves scaled to the iterative curve at the largest n
    ref = d[d.algorithm == "iterative"].sort_values("n")
    n = ref.n.values.astype(float); t = ref.time_ms.values
    ax[1].loglog(n, t[-1] * (n * np.log(n)) / (n[-1] * np.log(n[-1])), "k--", lw=1, label="c·n log n")
    ax[1].loglog(n, t[-1] * n**2 / n[-1]**2, "k:", lw=1, label="c·n²")
    ax[0].set(title="Running time", xlabel="input size n", ylabel="time (ms)")
    ax[1].set(title="Log-log (slope = exponent)", xlabel="input size n", ylabel="time (ms)")
    ax[2].set(title="Key comparisons", xlabel="input size n", ylabel="comparisons")
    for x in ax: x.grid(alpha=.3); x.legend()
    fig.suptitle(titles[sc], fontsize=14, fontweight="bold")
    fig.tight_layout()
    path = f"graphs/{sc}.png"
    fig.savefig(path, dpi=130); plt.close(fig)
    images.append((sc, path))

# Single overview graph: time vs n, 4 scenarios
fig, axs = plt.subplots(2, 3, figsize=(17, 8))
for x, sc in zip(axs.ravel(), scenarios):
    for algo in ["recursive", "iterative"]:
        a = df[(df.scenario == sc) & (df.algorithm == algo)].sort_values("n")
        x.plot(a.n, a.time_ms, "o-", color=colors[algo], label=algo)
    x.set(title=titles[sc], xlabel="input size n", ylabel="time (ms)"); x.grid(alpha=.3); x.legend()
fig.tight_layout(); fig.savefig("graphs/overview.png", dpi=130); plt.close(fig)

summary = pd.DataFrame(rows)
summary.to_csv("summary.csv", index=False)
print(summary.to_string(index=False))

# Self-contained HTML dashboard (the "website" view of the results)
def b64(p): return base64.b64encode(open(p, "rb").read()).decode()
html = ["<!doctype html><meta charset=utf-8><title>Quick Sort: Recursive vs Iterative</title>",
        "<style>body{font-family:system-ui;max-width:1200px;margin:2rem auto;padding:0 1rem}"
        "table{border-collapse:collapse}td,th{border:1px solid #ccc;padding:4px 10px}img{max-width:100%}</style>",
        "<h1>Quick Sort on Weather Data: Recursive vs Iterative</h1>",
        "<h2>Overview</h2><img src='data:image/png;base64,%s'>" % b64("graphs/overview.png"),
        "<h2>Estimated complexity</h2>", summary.to_html(index=False)]
for sc, p in images:
    html.append(f"<h2>{titles[sc]}</h2><img src='data:image/png;base64,{b64(p)}'>")
open("dashboard.html", "w").write("\n".join(html))
print("wrote graphs/, summary.csv, dashboard.html")
