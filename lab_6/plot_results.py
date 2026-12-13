"""Plot Lab 6 hashing results.

Run ``lab6_hashing`` first to write ``lab6_probes.csv`` (and the word list),
then:

    python plot_results.py

Outputs:
    lab6_probes.png     - average probes vs load factor
    lab6_word_freq.png  - top-10 word frequencies
"""

import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent


def read_csv(name):
    path = HERE / name
    if not path.exists():
        raise SystemExit(f"Missing {name}; run lab6_hashing first.")
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def plot_probes():
    data = defaultdict(lambda: {"load": [], "success": [], "unsuccess": []})
    for row in read_csv("lab6_probes.csv"):
        entry = data[row["strategy"]]
        entry["load"].append(float(row["load_factor"]))
        entry["success"].append(float(row["avg_success_probes"]))
        entry["unsuccess"].append(float(row["avg_unsuccess_probes"]))

    fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))
    for strategy, entry in data.items():
        axes[0].plot(entry["load"], entry["success"], marker="o", label=strategy)
        axes[1].plot(entry["load"], entry["unsuccess"], marker="o", label=strategy)

    axes[0].set_title("successful search")
    axes[1].set_title("unsuccessful search")
    for ax in axes:
        ax.set_xlabel("Load factor")
        ax.set_ylabel("Average probes")
        ax.grid(True, ls="--", alpha=0.4)
        ax.legend()

    fig.suptitle("Chaining vs linear probing")
    fig.tight_layout()
    fig.savefig(HERE / "lab6_probes.png", dpi=150)
    plt.close(fig)
    print("Wrote lab6_probes.png")


def plot_words():
    rows = read_csv("lab6_word_freq.csv")
    words = [r["word"] for r in rows]
    counts = [int(r["count"]) for r in rows]

    plt.figure()
    plt.bar(words, counts, color="#4c72b0")
    plt.xticks(rotation=45, ha="right")
    plt.ylabel("Count")
    plt.title("Top-10 word frequencies (std::unordered_map)")
    plt.grid(True, axis="y", ls="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(HERE / "lab6_word_freq.png", dpi=150)
    plt.close()
    print("Wrote lab6_word_freq.png")


def main():
    plot_probes()
    plot_words()


if __name__ == "__main__":
    main()
