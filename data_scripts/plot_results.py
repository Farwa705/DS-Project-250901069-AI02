"""Reads benchmarks/results.csv and writes one PNG per metric into report/plots/.

Run from anywhere:  python data_scripts/plot_results.py
Needs:              pip install matplotlib
"""
import csv
import os
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV_PATH = os.path.join(ROOT, "benchmarks", "results.csv")
OUT_DIR = os.path.join(ROOT, "report", "plots")
os.makedirs(OUT_DIR, exist_ok=True)

METRICS = [
    ("insert_ms", "Insertion time (N inserts)", "Time (ms)", True),
    ("search_ms", "Search time (10,000 lookups)", "Time (ms)", True),
    ("range_ms", "Range query time (100 queries, ~1% of keys each)", "Time (ms)", True),
    ("mixed_ms", "Mixed workload (10,000 ops: 60% search, 20% insert, 20% delete)", "Time (ms)", True),
    ("delete_ms", "Deletion time (10% of N removed)", "Time (ms)", True),
    ("memory_mb", "Memory footprint after N inserts", "Memory (MB)", False),
]
STYLE = {
    "LinkedList": ("#d62728", "o", "Linked List"),
    "HashTable": ("#1f77b4", "s", "Hash Table"),
    "AVLTree": ("#2ca02c", "^", "AVL Tree"),
}

data = defaultdict(lambda: defaultdict(dict))   # data[metric][structure][n] = value
with open(CSV_PATH, newline="") as f:
    for row in csv.DictReader(f):
        n = int(row["n"])
        for key, *_ in METRICS:
            data[key][row["structure"]][n] = float(row[key])

for key, title, ylabel, logy in METRICS:
    fig, ax = plt.subplots(figsize=(6.4, 4.2))
    for name, (color, marker, label) in STYLE.items():
        ns = sorted(data[key][name])
        ax.plot(ns, [data[key][name][n] for n in ns], color=color, marker=marker, linewidth=2, label=label)
    ax.set_xlabel("Number of records (N)")
    ax.set_ylabel(ylabel + (" - log scale" if logy else ""))
    ax.set_title(title, fontsize=10)
    if logy:
        ax.set_yscale("log")
    ax.set_xticks([10000, 25000, 50000, 100000])
    ax.set_xticklabels(["10k", "25k", "50k", "100k"])
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()
    fig.tight_layout()
    path = os.path.join(OUT_DIR, key.replace("_ms", "").replace("_mb", "") + ".png")
    fig.savefig(path, dpi=150)
    plt.close(fig)
    print("saved", path)
