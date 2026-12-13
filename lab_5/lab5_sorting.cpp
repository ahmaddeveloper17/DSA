// Lab 5: Recursion and divide-and-conquer - merge sort and quick sort
// Build: g++ -std=c++20 -O2 -Wall -Wextra lab5_sorting.cpp -o lab5_sorting
//
// Covers the lab tasks:
//   1. Merge sort and quick sort (verified against std::sort)
//   2. Benchmark pivot strategies (first, random, median-of-three) on
//      random, sorted and nearly-sorted input
//   3. Recurrences / master theorem are answered in README.md
// Writes lab5_sort_times.csv for plot_results.py.

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

template <class F>
double timeMs(F f) {
    const auto t0 = std::chrono::steady_clock::now();
    f();
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// ----------------------------- Merge sort ---------------------------------
void mergeSortRange(std::vector<int>& a, std::vector<int>& tmp, int lo, int hi) {
    if (hi - lo < 1) return;
    const int mid = lo + (hi - lo) / 2;
    mergeSortRange(a, tmp, lo, mid);
    mergeSortRange(a, tmp, mid + 1, hi);
    std::merge(a.begin() + lo, a.begin() + mid + 1, a.begin() + mid + 1,
               a.begin() + hi + 1, tmp.begin() + lo);
    std::copy(tmp.begin() + lo, tmp.begin() + hi + 1, a.begin() + lo);
}

void mergeSort(std::vector<int>& a) {
    if (a.size() < 2) return;
    std::vector<int> tmp(a.size());
    mergeSortRange(a, tmp, 0, static_cast<int>(a.size()) - 1);
}

// ------------------------------ Quick sort --------------------------------
enum class Pivot { First, Random, MedianOfThree };

const char* pivotName(Pivot p) {
    switch (p) {
        case Pivot::First: return "first";
        case Pivot::Random: return "random";
        case Pivot::MedianOfThree: return "median3";
    }
    return "?";
}

void choosePivot(std::vector<int>& a, int lo, int hi, Pivot p, std::mt19937& rng) {
    if (p == Pivot::Random) {
        std::uniform_int_distribution<int> dist(lo, hi);
        std::swap(a[lo], a[dist(rng)]);
    } else if (p == Pivot::MedianOfThree) {
        const int mid = lo + (hi - lo) / 2;
        if (a[mid] < a[lo]) std::swap(a[mid], a[lo]);
        if (a[hi] < a[lo]) std::swap(a[hi], a[lo]);
        if (a[hi] < a[mid]) std::swap(a[hi], a[mid]);
        std::swap(a[lo], a[mid]);  // median value now at lo
    }
}

int partition(std::vector<int>& a, int lo, int hi) {
    const int pivot = a[lo];
    int i = lo;
    for (int j = lo + 1; j <= hi; ++j) {
        if (a[j] < pivot) {
            ++i;
            std::swap(a[i], a[j]);
        }
    }
    std::swap(a[lo], a[i]);
    return i;
}

// Recurses into the smaller partition and loops on the larger one, so the
// recursion depth stays O(log n) even for the worst-case first-pivot input
// (classic tail-recursion elimination). Time complexity is unchanged.
void quickSortRange(std::vector<int>& a, int lo, int hi, Pivot p,
                    std::mt19937& rng) {
    while (lo < hi) {
        choosePivot(a, lo, hi, p, rng);
        const int pivotIdx = partition(a, lo, hi);
        if (pivotIdx - lo < hi - pivotIdx) {
            quickSortRange(a, lo, pivotIdx - 1, p, rng);
            lo = pivotIdx + 1;
        } else {
            quickSortRange(a, pivotIdx + 1, hi, p, rng);
            hi = pivotIdx - 1;
        }
    }
}

void quickSort(std::vector<int>& a, Pivot p, std::mt19937& rng) {
    if (a.size() < 2) return;
    quickSortRange(a, 0, static_cast<int>(a.size()) - 1, p, rng);
}

// ----------------------------- Benchmark ----------------------------------
void benchmarkCase(std::size_t n, const std::string& dataName,
                   const std::vector<int>& base, std::ofstream& out) {
    std::vector<int> expected = base;
    std::sort(expected.begin(), expected.end());

    {
        std::vector<int> v = base;
        const double ms = timeMs([&] { mergeSort(v); });
        assert(v == expected);
        out << n << ",merge," << dataName << "," << ms << '\n';
    }

    for (Pivot p : {Pivot::First, Pivot::Random, Pivot::MedianOfThree}) {
        std::vector<int> v = base;
        std::mt19937 rng(12345u);  // same seed -> reproducible pivot choices
        const double ms =
            timeMs([&] { quickSort(v, p, rng); });
        assert(v == expected);
        out << n << ",quick-" << pivotName(p) << "," << dataName << "," << ms
            << '\n';
    }
}

std::vector<int> makeRandom(std::size_t n, std::mt19937& rng) {
    std::uniform_int_distribution<int> dist(0, 1'000'000);
    std::vector<int> v(n);
    for (auto& x : v) x = dist(rng);
    return v;
}

std::vector<int> makeNearlySorted(std::size_t n, std::mt19937& rng) {
    std::vector<int> v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<int>(i);
    // A few random swaps -> nearly sorted with a handful of inversions.
    std::uniform_int_distribution<std::size_t> idx(0, n - 1);
    for (std::size_t k = 0; k < n / 20 + 1; ++k) std::swap(v[idx(rng)], v[idx(rng)]);
    return v;
}

}  // namespace

int main() {
    std::mt19937 rng(2024u);
    const std::vector<std::size_t> sizes = {500, 1'000, 2'000, 4'000};

    std::ofstream out("lab5_sort_times.csv");
    out << "n,algorithm,data,time_ms\n";

    std::cout << "=== Lab 5: merge sort vs quick sort pivot strategies ===\n";
    std::cout << std::fixed << std::setprecision(3);

    for (std::size_t n : sizes) {
        const std::vector<int> randomData = makeRandom(n, rng);
        const std::vector<int> sortedData = [n] {
            std::vector<int> v(n);
            for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<int>(i);
            return v;
        }();
        const std::vector<int> nearlyData = makeNearlySorted(n, rng);

        std::cout << "\nn = " << n << '\n';
        for (const auto& [name, data] :
             std::vector<std::pair<std::string, std::vector<int>>>{
                 {"random", randomData},
                 {"sorted", sortedData},
                 {"nearly-sorted", nearlyData}}) {
            const std::size_t before = static_cast<std::size_t>(out.tellp());
            benchmarkCase(n, name, data, out);
            (void)before;
            std::cout << "  " << std::setw(14) << name << " done\n";
        }
    }

    std::cout << "\nWrote lab5_sort_times.csv. Run: python plot_results.py\n";
    return 0;
}
