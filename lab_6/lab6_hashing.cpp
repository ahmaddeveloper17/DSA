// Lab 6: Hashing and hash tables
// Build: g++ -std=c++20 -O2 -Wall -Wextra lab6_hashing.cpp -o lab6_hashing
//
// Covers the lab tasks:
//   1. Separate chaining and linear probing (with tombstones); compare probes
//   2. Word frequencies with std::unordered_map
//   3. Prime table sizes (explained in README.md)
// Writes lab6_probes.csv and lab6_word_freq.csv for plot_results.py.

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <list>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// Separate chaining: each bucket is a std::list of key/value pairs.
// ---------------------------------------------------------------------------
class ChainedHashTable {
public:
    explicit ChainedHashTable(std::size_t buckets)
        : buckets_(buckets), table_(buckets) {}

    void insert(const std::string& key, const std::string& value) {
        auto& bucket = table_[hash(key)];
        for (auto& kv : bucket) {
            if (kv.first == key) { kv.second = value; return; }
        }
        bucket.emplace_back(key, value);
        ++size_;
    }

    bool find(const std::string& key, std::string& out,
              long long& probes) const {
        probes = 0;
        const auto& bucket = table_[hash(key)];
        for (const auto& kv : bucket) {
            ++probes;
            if (kv.first == key) { out = kv.second; return true; }
        }
        return false;
    }

    bool remove(const std::string& key) {
        auto& bucket = table_[hash(key)];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (it->first == key) {
                bucket.erase(it);
                --size_;
                return true;
            }
        }
        return false;
    }

    std::size_t size() const { return size_; }
    std::size_t buckets() const { return buckets_; }

private:
    std::size_t hash(const std::string& s) const {
        std::size_t h = 0;
        for (unsigned char c : s) h = (h * 131 + c) % buckets_;
        return h;
    }

    std::size_t buckets_;
    std::vector<std::list<std::pair<std::string, std::string>>> table_;
    std::size_t size_ = 0;
};

// ---------------------------------------------------------------------------
// Linear probing with tombstones (Deleted slots) so deletion is correct.
// ---------------------------------------------------------------------------
class LinearProbeTable {
    enum class State { Empty, Occupied, Deleted };
    struct Slot {
        std::string key;
        std::string value;
        State state = State::Empty;
    };

public:
    explicit LinearProbeTable(std::size_t capacity)
        : capacity_(capacity), slots_(capacity) {}

    bool insert(const std::string& key, const std::string& value,
                long long& probes) {
        probes = 0;
        const std::size_t start = hash(key);
        std::size_t firstDeleted = capacity_;
        for (std::size_t i = 0; i < capacity_; ++i) {
            const std::size_t pos = (start + i) % capacity_;
            ++probes;
            Slot& slot = slots_[pos];
            if (slot.state == State::Occupied) {
                if (slot.key == key) { slot.value = value; return true; }
            } else if (slot.state == State::Deleted) {
                if (firstDeleted == capacity_) firstDeleted = pos;
            } else {
                const std::size_t target =
                    (firstDeleted != capacity_) ? firstDeleted : pos;
                slots_[target].key = key;
                slots_[target].value = value;
                slots_[target].state = State::Occupied;
                ++size_;
                return true;
            }
        }
        if (firstDeleted != capacity_) {
            Slot& slot = slots_[firstDeleted];
            slot.key = key;
            slot.value = value;
            slot.state = State::Occupied;
            ++size_;
            return true;
        }
        return false;  // table full
    }

    bool find(const std::string& key, std::string& out,
              long long& probes) const {
        probes = 0;
        const std::size_t start = hash(key);
        for (std::size_t i = 0; i < capacity_; ++i) {
            const std::size_t pos = (start + i) % capacity_;
            const Slot& slot = slots_[pos];
            ++probes;
            if (slot.state == State::Empty) return false;
            if (slot.state == State::Occupied && slot.key == key) {
                out = slot.value;
                return true;
            }
        }
        return false;
    }

    bool erase(const std::string& key) {
        const std::size_t start = hash(key);
        for (std::size_t i = 0; i < capacity_; ++i) {
            const std::size_t pos = (start + i) % capacity_;
            Slot& slot = slots_[pos];
            if (slot.state == State::Empty) return false;
            if (slot.state == State::Occupied && slot.key == key) {
                slot.state = State::Deleted;  // tombstone
                --size_;
                return true;
            }
        }
        return false;
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }

private:
    std::size_t hash(const std::string& s) const {
        std::size_t h = 0;
        for (unsigned char c : s) h = (h * 131 + c) % capacity_;
        return h;
    }

    std::size_t capacity_;
    std::vector<Slot> slots_;
    std::size_t size_ = 0;
};

// ---------------------------------------------------------------------------
// Benchmark probes for load factors 0.5, 0.7, 0.9.
// ---------------------------------------------------------------------------
void runProbeBenchmark() {
    const std::size_t capacity = 10007;  // prime
    const std::vector<double> loadFactors = {0.5, 0.7, 0.9};

    std::ofstream out("lab6_probes.csv");
    out << "strategy,load_factor,avg_success_probes,avg_unsuccess_probes\n";

    std::cout << "=== Task 1: probes vs load factor (capacity " << capacity
              << ", prime) ===\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << std::setw(10) << "strategy" << std::setw(8) << "load"
              << std::setw(14) << "success" << std::setw(14) << "unsuccess"
              << '\n';

    for (double load : loadFactors) {
        const std::size_t n = static_cast<std::size_t>(load * capacity);

        std::vector<std::string> keys;
        keys.reserve(n);
        for (std::size_t i = 0; i < n; ++i) keys.push_back("id" + std::to_string(i));
        std::vector<std::string> missing;
        missing.reserve(n);
        for (std::size_t i = 0; i < n; ++i)
            missing.push_back("missing" + std::to_string(i));

        // ---- separate chaining ----
        {
            ChainedHashTable table(capacity);
            for (const auto& k : keys) table.insert(k, "name_" + k);

            long long total = 0;
            std::string value;
            for (const auto& k : keys) {
                long long probes = 0;
                const bool ok = table.find(k, value, probes);
                assert(ok);
                total += probes;
            }
            const double success = static_cast<double>(total) / n;

            total = 0;
            for (const auto& k : missing) {
                long long probes = 0;
                const bool ok = table.find(k, value, probes);
                assert(!ok);
                total += probes;
            }
            const double unsuccess = static_cast<double>(total) / n;

            out << "chaining," << load << "," << success << ","
                << unsuccess << '\n';
            std::cout << std::setw(10) << "chaining" << std::setw(8) << load
                      << std::setw(14) << success << std::setw(14)
                      << unsuccess << '\n';
        }

        // ---- linear probing ----
        {
            LinearProbeTable table(capacity);
            for (const auto& k : keys) {
                long long probes = 0;
                const bool ok = table.insert(k, "name_" + k, probes);
                assert(ok);
            }

            long long total = 0;
            std::string value;
            for (const auto& k : keys) {
                long long probes = 0;
                const bool ok = table.find(k, value, probes);
                assert(ok);
                total += probes;
            }
            const double success = static_cast<double>(total) / n;

            total = 0;
            for (const auto& k : missing) {
                long long probes = 0;
                const bool ok = table.find(k, value, probes);
                assert(!ok);
                total += probes;
            }
            const double unsuccess = static_cast<double>(total) / n;

            out << "linear," << load << "," << success << "," << unsuccess
                << '\n';
            std::cout << std::setw(10) << "linear" << std::setw(8) << load
                      << std::setw(14) << success << std::setw(14)
                      << unsuccess << '\n';
        }
    }
}

// ---------------------------------------------------------------------------
// Task 2: word frequencies with std::unordered_map.
// ---------------------------------------------------------------------------
std::string readCorpus() {
    std::ifstream in("corpus.txt");
    if (!in) {
        return "a stack is a data structure a queue is a data structure "
               "hashing maps keys to values and a hash table stores keys "
               "a good hash function spreads keys evenly over the table";
    }
    std::string text;
    std::string line;
    while (std::getline(in, line)) {
        text += line;
        text += ' ';
    }
    return text;
}

std::vector<std::pair<std::string, int>> wordFrequencies(
    const std::string& text, std::size_t topN) {
    std::unordered_map<std::string, int> freq;
    std::string word;
    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            word.push_back(static_cast<char>(std::tolower(c)));
        } else if (!word.empty()) {
            ++freq[word];
            word.clear();
        }
    }
    if (!word.empty()) ++freq[word];

    std::vector<std::pair<std::string, int>> items(freq.begin(), freq.end());
    std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    if (items.size() > topN) items.resize(topN);
    return items;
}

void runWordFrequency() {
    const std::string text = readCorpus();
    const auto top = wordFrequencies(text, 10);

    std::ofstream out("lab6_word_freq.csv");
    out << "word,count\n";
    std::cout << "\n=== Task 2: top-10 word frequencies ===\n";
    for (const auto& [word, count] : top) {
        out << word << "," << count << '\n';
        std::cout << std::setw(14) << word << " : " << count << '\n';
    }
}

int main() {
    std::cout << "=== Correctness checks ===\n";
    {
        ChainedHashTable chained(101);
        chained.insert("2024001", "Ada");
        chained.insert("2024002", "Linus");
        std::string value;
        long long probes = 0;
        assert(chained.find("2024001", value, probes) && value == "Ada");
        chained.insert("2024001", "Ada Lovelace");  // update
        assert(chained.find("2024001", value, probes) &&
               value == "Ada Lovelace");
        assert(chained.remove("2024002"));
        assert(!chained.find("2024002", value, probes));
    }
    {
        LinearProbeTable table(7);  // small prime -> forced collisions
        const std::vector<std::string> keys = {"alpha", "beta", "gamma",
                                               "delta", "epsilon", "zeta"};
        for (const auto& k : keys) {
            long long probes = 0;
            assert(table.insert(k, "v_" + k, probes));
        }
        assert(table.erase("beta"));  // leaves a tombstone
        std::string value;
        long long probes = 0;
        for (const auto& k : keys) {
            if (k == "beta") {
                assert(!table.find(k, value, probes));
            } else {
                assert(table.find(k, value, probes));
            }
        }
        assert(table.insert("beta", "v_beta", probes));  // reuse tombstone
        assert(table.find("beta", value, probes));
    }
    std::cout << "chaining and linear probing (with tombstones) verified.\n";

    runProbeBenchmark();
    runWordFrequency();

    std::cout << "\nWrote lab6_probes.csv and lab6_word_freq.csv. "
                 "Run: python plot_results.py\n";
    return 0;
}
