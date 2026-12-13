"""Plot Lab 2 stack benchmark (ArrayStack vs LinkedStack).

Run ``lab2_stacks`` first to write ``lab2_stack_benchmark.csv``, then:

    python plot_results.py
"""

import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent


def main():
    path = HERE / "lab2_stack_benchmark.csv"
    if not path.exists():
        raise SystemExit("Missing lab2_stack_benchmark.csv; run lab2_stacks first.")

    data = defaultdict(lambda: {"n": [], "push": [], "pop": []})
    with path.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            entry = data[row["structure"]]
            entry["n"].append(int(row["n"]))
            entry["push"].append(float(row["push_ms"]))
            entry["pop"].append(float(row["pop_ms"]))

    fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))
    for structure, entry in data.items():
        axes[0].plot(entry["n"], entry["push"], marker="o", label=structure)
        axes[1].plot(entry["n"], entry["pop"], marker="o", label=structure)

    axes[0].set_title("push time")
    axes[1].set_title("pop time")
    for ax in axes:
        ax.set_xlabel("Number of operations n")
        ax.set_ylabel("Time (ms)")
        ax.grid(True, ls="--", alpha=0.4)
        ax.legend()

    fig.suptitle("ArrayStack vs LinkedStack")
    fig.tight_layout()
    fig.savefig(HERE / "lab2_stack_benchmark.png", dpi=150)
    plt.close(fig)
    print("Wrote lab2_stack_benchmark.png")


if __name__ == "__main__":
    main()
