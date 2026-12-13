"""Plot Lab 1 benchmark results.

Run ``search_sort`` first to generate the CSV files, then run this script:

    python plot_results.py

Outputs (written next to this script):
    sort_times.png    - sorting time vs n (Task 2)
    search_times.png  - per-query search time vs n (Task 1)
    comparisons.png   - insertion sort comparison counts (Task 3)
"""

import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent


def read_csv(name):
    path = HERE / name
    if not path.exists():
        raise SystemExit(
            f"Missing {name}. Compile and run search_sort first "
            f"(it writes the CSV files into the current directory)."
        )
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def plot_series(series, xlabel, ylabel, title, out_name, log_x=True, log_y=True):
    plt.figure()
    for label, points in series.items():
        points.sort()
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        plt.plot(xs, ys, marker="o", label=label)
    if log_x:
        plt.xscale("log")
    if log_y:
        plt.yscale("log")
    plt.xlabel(xlabel)
    plt.ylabel(ylabel)
    plt.title(title)
    plt.grid(True, which="both", ls="--", alpha=0.4)
    plt.legend()
    plt.tight_layout()
    plt.savefig(HERE / out_name, dpi=150)
    plt.close()
    print(f"Wrote {out_name}")


def plot_sort():
    series = defaultdict(list)
    for row in read_csv("times.csv"):
        series[row["algorithm"]].append(
            (float(row["n"]), float(row["time_ms"]))
        )
    plot_series(
        series,
        xlabel="Input size n",
        ylabel="Time (ms)",
        title="Sorting time vs input size",
        out_name="sort_times.png",
    )


def plot_search():
    series = defaultdict(list)
    for row in read_csv("search_times.csv"):
        series[row["algorithm"]].append(
            (float(row["n"]), float(row["avg_us_per_query"]))
        )
    plot_series(
        series,
        xlabel="Input size n",
        ylabel="Average time per query (us)",
        title="Search time per query vs input size (1,000,000 queries)",
        out_name="search_times.png",
    )


def plot_comparisons():
    series = defaultdict(list)
    for row in read_csv("comparisons.csv"):
        series[row["data"]].append(
            (float(row["n"]), float(row["comparisons"]))
        )
    plot_series(
        series,
        xlabel="Input size n",
        ylabel="Comparisons",
        title="Insertion sort comparisons by input order",
        out_name="comparisons.png",
        log_x=False,
        log_y=False,
    )


def main():
    plot_sort()
    plot_search()
    plot_comparisons()


if __name__ == "__main__":
    main()
