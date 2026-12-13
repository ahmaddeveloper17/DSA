"""Plot Lab 3 results.

Run ``lab3_queues`` first to write the CSV files, then:

    python plot_results.py

Outputs:
    lab3_bays.png      - average waiting time vs number of bays
    lab3_policies.png  - FIFO vs priority average waiting time
"""

import csv
from pathlib import Path

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent


def read_csv(name):
    path = HERE / name
    if not path.exists():
        raise SystemExit(f"Missing {name}; run lab3_queues first.")
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def plot_bays():
    rows = read_csv("lab3_bays.csv")
    bays = [int(r["bays"]) for r in rows]
    waits = [float(r["avg_wait"]) for r in rows]

    plt.figure()
    plt.plot(bays, waits, marker="o")
    plt.xlabel("Number of unloading bays")
    plt.ylabel("Average waiting time")
    plt.title("Grain-silo simulation: waiting time vs bays")
    plt.xticks(bays)
    plt.grid(True, ls="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(HERE / "lab3_bays.png", dpi=150)
    plt.close()
    print("Wrote lab3_bays.png")


def plot_policies():
    rows = read_csv("lab3_policies.csv")
    policies = [r["policy"] for r in rows]
    waits = [float(r["avg_wait"]) for r in rows]

    plt.figure()
    plt.bar(policies, waits, color=["#4c72b0", "#dd8452"])
    plt.ylabel("Average waiting time")
    plt.title("FIFO vs priority scheduling")
    plt.grid(True, axis="y", ls="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(HERE / "lab3_policies.png", dpi=150)
    plt.close()
    print("Wrote lab3_policies.png")


def main():
    plot_bays()
    plot_policies()


if __name__ == "__main__":
    main()
