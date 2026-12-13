// Lab 1: Complexity Analysis and Benchmarking of Searching and Sorting
// Build: g++ -std=c++20 -O2 -Wall -Wextra search_sort.cpp -o search_sort
//
// Produces three CSV files used by plot_results.py:
//   times.csv         -> sorting run times (Task 2)
//   search_times.csv  -> linear vs binary search (Task 1)
//   comparisons.csv   -> insertion sort comparison counts (Task 3)

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

namespace {

template <class F>
double timeMs(F f) {
    const auto t0 = std::chrono::steady_clock::now();
    f();
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// Returns the index of key, or -1. `comparisons` reports work done.
int linearSearch(const std::vector<int>& a, int key, long long& comparisons) {
    comparisons = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        ++comparisons;
        if (a[i] == key) return static_cast<int>(i);
    }
    return -1;
}

// Requires `a` to be sorted ascending. `comparisons` reports work done.
int binarySearch(const std::vector<int>& a, int key, long long& comparisons) {
    comparisons = 0;
    int lo = 0;
    int hi = static_cast<int>(a.size()) - 1;
    while (lo <= hi) {
        ++comparisons;
        const int mid = lo + (hi - lo) / 2;  // avoids (lo + hi) overflow
        if (a[mid] == key) return mid;
        if (a[mid] < key) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

// Sorts ascending in place and returns the number of key comparisons.
long long insertionSort(std::vector<int>& a) {
    long long comparisons = 0;
    for (std::size_t i = 1; i < a.size(); ++i) {
        const int key = a[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0) {
            ++comparisons;
            if (a[j] > key) {
                a[j + 1] = a[j];
                --j;
            } else {
                break;
            }
        }
        a[j + 1] = key;
    }
    return comparisons;
}

// Sorts ascending in place and returns the number of key comparisons.
long long selectionSort(std::vector<int>& a) {
    long long comparisons = 0;
    for (std::size_t i = 0; i + 1 < a.size(); ++i) {
        std::size_t minIdx = i;
        for (std::size_t j = i + 1; j < a.size(); ++j) {
            ++comparisons;
            if (a[j] < a[minIdx]) minIdx = j;
        }
        if (minIdx != i) std::swap(a[i], a[minIdx]);
    }
    return comparisons;
}

std::vector<int> makeRandom(std::size_t n, std::mt19937& rng,
                            std::uniform_int_distribution<int>& dist) {
    std::vector<int> v(n);
    for (auto& x : v) x = dist(rng);
    return v;
}

void runSearchBenchmark(std::mt19937& rng,
                        std::uniform_int_distribution<int>& valueDist) {
    std::cout << "=== Task 1: linear vs binary search (1,000,000 queries) ===\n";

    const std::vector<std::size_t> sizes = {1'000, 5'000, 10'000,
                                            25'000, 50'000, 100'000};
    const std::size_t queryCount = 1'000'000;

    std::ofstream out("search_times.csv");
    out << "n,algorithm,total_ms,avg_us_per_query,avg_comparisons\n";

    for (std::size_t n : sizes) {
        std::vector<int> data = makeRandom(n, rng, valueDist);
        std::sort(data.begin(), data.end());  // binary search needs sorted input

        // Half the queries exist in the array, half are guaranteed absent.
        std::uniform_int_distribution<std::size_t> idxDist(0, n - 1);
        std::vector<int> keys(queryCount);
        for (std::size_t q = 0; q < queryCount; ++q) {
            keys[q] = (q % 2 == 0) ? data[idxDist(rng)]
                                   : valueDist(rng) + 2'000'000;
        }

        volatile long long sink = 0;  // prevents dead-code elimination
        long long perQuery = 0;
        long long totalComps = 0;

        const double linMs = timeMs([&] {
            for (int k : keys) {
                sink = sink + linearSearch(data, k, perQuery);
                totalComps += perQuery;
            }
        });
        const double linComps =
            static_cast<double>(totalComps) / static_cast<double>(queryCount);

        totalComps = 0;
        const double binMs = timeMs([&] {
            for (int k : keys) {
                sink = sink + binarySearch(data, k, perQuery);
                totalComps += perQuery;
            }
        });
        const double binComps =
            static_cast<double>(totalComps) / static_cast<double>(queryCount);

        out << n << ",linear," << linMs << ","
            << (linMs * 1000.0 / static_cast<double>(queryCount)) << ","
            << linComps << '\n';
        out << n << ",binary," << binMs << ","
            << (binMs * 1000.0 / static_cast<double>(queryCount)) << ","
            << binComps << '\n';

        std::cout << "n=" << std::setw(7) << n
                  << "  linear=" << std::setw(10) << std::fixed
                  << std::setprecision(2) << linMs << " ms"
                  << "  binary=" << std::setw(8) << binMs << " ms\n";
    }
}

void runSortBenchmark(std::mt19937& rng,
                      std::uniform_int_distribution<int>& valueDist) {
    std::cout
        << "\n=== Task 2: insertion vs selection vs std::sort ===\n";

    // O(n^2) sorts are kept to modest n so the benchmark finishes quickly.
    const std::vector<std::size_t> simpleSizes = {1'000, 2'000, 4'000,
                                                  8'000, 16'000, 32'000};
    // std::sort is O(n log n) and can handle much larger inputs.
    const std::vector<std::size_t> largeStdSizes = {64'000, 128'000, 256'000,
                                                    512'000, 1'000'000};

    std::ofstream out("times.csv");
    out << "n,algorithm,time_ms\n";

    for (std::size_t n : simpleSizes) {
        const std::vector<int> base = makeRandom(n, rng, valueDist);

        std::vector<int> v = base;
        const double insMs = timeMs([&] { insertionSort(v); });
        const bool insOk = std::is_sorted(v.begin(), v.end());

        v = base;
        const double selMs = timeMs([&] { selectionSort(v); });
        const bool selOk = std::is_sorted(v.begin(), v.end());

        v = base;
        const double stdMs = timeMs([&] { std::sort(v.begin(), v.end()); });
        const bool stdOk = std::is_sorted(v.begin(), v.end());

        out << n << ",insertion," << insMs << '\n';
        out << n << ",selection," << selMs << '\n';
        out << n << ",std::sort," << stdMs << '\n';

        std::cout << "n=" << std::setw(7) << n
                  << "  insertion=" << std::setw(10) << std::fixed
                  << std::setprecision(2) << insMs
                  << "  selection=" << std::setw(10) << selMs
                  << "  std::sort=" << std::setw(8) << stdMs
                  << "  verified=" << (insOk && selOk && stdOk ? "yes" : "NO")
                  << "\n";
    }

    for (std::size_t n : largeStdSizes) {
        std::vector<int> v = makeRandom(n, rng, valueDist);
        const double stdMs = timeMs([&] { std::sort(v.begin(), v.end()); });
        const bool ok = std::is_sorted(v.begin(), v.end());

        out << n << ",std::sort," << stdMs << '\n';
        std::cout << "n=" << std::setw(7) << n
                  << "  std::sort=" << std::setw(10) << std::fixed
                  << std::setprecision(2) << stdMs
                  << "  verified=" << (ok ? "yes" : "NO") << "\n";
    }
}

void runComparisonCount(std::mt19937& rng,
                        std::uniform_int_distribution<int>& valueDist) {
    std::cout << "\n=== Task 3: insertion sort comparison counts ===\n";

    const std::vector<std::size_t> sizes = {1'000, 2'000, 4'000, 8'000, 16'000};

    std::ofstream out("comparisons.csv");
    out << "n,data,comparisons\n";

    for (std::size_t n : sizes) {
        std::vector<int> sorted(n);
        std::iota(sorted.begin(), sorted.end(), 0);

        std::vector<int> reversed = sorted;
        std::reverse(reversed.begin(), reversed.end());

        std::vector<int> randomData = makeRandom(n, rng, valueDist);

        const long long cSorted = insertionSort(sorted);
        const long long cReverse = insertionSort(reversed);
        const long long cRandom = insertionSort(randomData);

        out << n << ",sorted," << cSorted << '\n';
        out << n << ",reverse," << cReverse << '\n';
        out << n << ",random," << cRandom << '\n';

        std::cout << "n=" << std::setw(6) << n
                  << "  sorted=" << std::setw(10) << cSorted
                  << "  reverse=" << std::setw(10) << cReverse
                  << "  random=" << std::setw(10) << cRandom << "\n";
    }
}

}  // namespace

int main() {
    std::mt19937 rng(2024u);  // fixed seed -> reproducible benchmarks
    std::uniform_int_distribution<int> valueDist(0, 1'000'000);

    runSearchBenchmark(rng, valueDist);
    runSortBenchmark(rng, valueDist);
    runComparisonCount(rng, valueDist);

    std::cout << "\nWrote times.csv, search_times.csv and comparisons.csv.\n"
              << "Now run: python plot_results.py\n";
    return 0;
}
