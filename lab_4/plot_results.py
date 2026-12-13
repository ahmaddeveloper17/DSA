"""Plot Lab 4 linked-list benchmark.

Run ``lab4_linked_lists`` first to write ``lab4_benchmark.csv``, then:

    python plot_results.py
"""

import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent


def main():
    path = HERE / "lab4_benchmark.csv"
    if not path.exists():
        raise SystemExit("Missing lab4_benchmark.csv; run lab4_linked_lists first.")

    data = defaultdict(lambda: {"n": [], "build": [], "scan": []})
    with path.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            entry = data[row["structure"]]
            entry["n"].append(int(row["n"]))
            entry["build"].append(float(row["build_ms"]))
            entry["scan"].append(float(row["scan_ms"]))

    fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))
    for structure, entry in data.items():
        axes[0].plot(entry["n"], entry["build"], marker="o", label=structure)
        axes[1].plot(entry["n"], entry["scan"], marker="o", label=structure)

    axes[0].set_title("build (push_back)")
    axes[1].set_title("full scan (contains)")
    for ax in axes:
        ax.set_xlabel("Number of nodes n")
        ax.set_ylabel("Time (ms)")
        ax.grid(True, ls="--", alpha=0.4)
        ax.legend()

    fig.suptitle("Singly vs doubly linked list")
    fig.tight_layout()
    fig.savefig(HERE / "lab4_benchmark.png", dpi=150)
    plt.close(fig)
    print("Wrote lab4_benchmark.png")


if __name__ == "__main__":
    main()
