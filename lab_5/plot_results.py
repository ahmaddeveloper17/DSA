"""Plot Lab 5 sorting benchmark.

Run ``lab5_sorting`` first to write ``lab5_sort_times.csv``, then:

    python plot_results.py

Outputs:
    lab5_pivots_sorted.png  - quick-sort pivot strategies on sorted input
    lab5_random.png         - all algorithms on random input
"""

import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent


def read_rows():
    path = HERE / "lab5_sort_times.csv"
    if not path.exists():
        raise SystemExit("Missing lab5_sort_times.csv; run lab5_sorting first.")
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def series_for(rows, data_name):
    series = defaultdict(list)
    for row in rows:
        if row["data"] == data_name:
            series[row["algorithm"]].append(
                (int(row["n"]), float(row["time_ms"]))
            )
    for points in series.values():
        points.sort()
    return series


def draw(series, title, out_name):
    plt.figure()
    for label, points in series.items():
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        plt.plot(xs, ys, marker="o", label=label)
    plt.xlabel("Input size n")
    plt.ylabel("Time (ms)")
    plt.title(title)
    plt.grid(True, ls="--", alpha=0.4)
    plt.legend()
    plt.tight_layout()
    plt.savefig(HERE / out_name, dpi=150)
    plt.close()
    print(f"Wrote {out_name}")


def main():
    rows = read_rows()
    draw(series_for(rows, "sorted"),
         "Quick-sort pivot strategies on sorted input",
         "lab5_pivots_sorted.png")
    draw(series_for(rows, "random"),
         "Merge sort vs quick sort on random input",
         "lab5_random.png")


if __name__ == "__main__":
    main()
