// Lab 3: Queues, circular queues and priority queues
// Build: g++ -std=c++20 -O2 -Wall -Wextra lab3_queues.cpp -o lab3_queues
//
// Covers the three lab tasks:
//   1. CircularQueue<T> with explicit full/empty detection
//   2. Grain-silo simulation with 1, 2 and 3 unloading bays (FIFO)
//   3. Priority-based scheduler compared with FIFO
// Writes lab3_bays.csv and lab3_policies.csv for plot_results.py.

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <vector>

// ---------------------------------------------------------------------------
// Circular (ring-buffer) queue with a fixed capacity.
// head = index of front, tail = index where the next item is written,
// count = number of stored items (this distinguishes full from empty).
// ---------------------------------------------------------------------------
template <typename T>
class CircularQueue {
public:
    explicit CircularQueue(std::size_t capacity)
        : data_(capacity), capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("capacity must be > 0");
    }

    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == capacity_; }
    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }

    void enqueue(const T& value) {
        if (full()) throw std::overflow_error("CircularQueue is full");
        data_[tail_] = value;
        tail_ = (tail_ + 1) % capacity_;
        ++count_;
    }

    T dequeue() {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        const T value = data_[head_];
        head_ = (head_ + 1) % capacity_;
        --count_;
        return value;
    }

    const T& front() const {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        return data_[head_];
    }

    const T& back() const {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        return data_[(tail_ + capacity_ - 1) % capacity_];
    }

private:
    std::vector<T> data_;
    std::size_t capacity_;
    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t count_ = 0;
};

// ---------------------------------------------------------------------------
// Task 2: grain-silo simulation.
// Trucks arrive with random inter-arrival times; each takes a fixed service
// time. Assigning every truck to the earliest-free bay is equivalent to a
// FIFO waiting line served by `bays` identical servers.
// ---------------------------------------------------------------------------
double simulateSilo(int bays, int trucks, double serviceTime,
                    std::mt19937& rng) {
    std::uniform_real_distribution<double> interArrival(1.0, 9.0);
    // Min-heap of the times each bay becomes free.
    std::priority_queue<double, std::vector<double>, std::greater<double>> freeAt;
    for (int b = 0; b < bays; ++b) freeAt.push(0.0);

    double now = 0.0;
    double totalWait = 0.0;
    for (int t = 0; t < trucks; ++t) {
        now += interArrival(rng);
        const double bayFree = freeAt.top();
        freeAt.pop();
        const double start = std::max(now, bayFree);
        totalWait += start - now;
        freeAt.push(start + serviceTime);
    }
    return totalWait / static_cast<double>(trucks);
}

// ---------------------------------------------------------------------------
// Task 3: FIFO vs non-preemptive priority scheduling.
// ---------------------------------------------------------------------------
struct Job {
    int id;
    double arrival;
    double duration;
    int priority;  // larger number == more important
};

std::vector<Job> makeJobs(int count, std::mt19937& rng) {
    std::uniform_real_distribution<double> interArrival(1.0, 9.0);
    std::uniform_real_distribution<double> duration(1.0, 8.0);
    std::uniform_int_distribution<int> priority(1, 5);

    std::vector<Job> jobs;
    jobs.reserve(static_cast<std::size_t>(count));
    double t = 0.0;
    for (int i = 0; i < count; ++i) {
        t += interArrival(rng);
        jobs.push_back(Job{i, t, duration(rng), priority(rng)});
    }
    return jobs;
}

double averageWaitFifo(std::vector<Job> jobs) {
    std::sort(jobs.begin(), jobs.end(),
              [](const Job& a, const Job& b) { return a.arrival < b.arrival; });
    double now = 0.0;
    double total = 0.0;
    for (const Job& j : jobs) {
        now = std::max(now, j.arrival);
        total += now - j.arrival;
        now += j.duration;
    }
    return total / static_cast<double>(jobs.size());
}

double averageWaitPriority(std::vector<Job> jobs) {
    std::sort(jobs.begin(), jobs.end(),
              [](const Job& a, const Job& b) { return a.arrival < b.arrival; });

    // Top of the heap is served next: highest priority, then earliest arrival.
    auto cmp = [](const Job& a, const Job& b) {
        if (a.priority != b.priority) return a.priority < b.priority;
        return a.arrival > b.arrival;
    };
    std::priority_queue<Job, std::vector<Job>, decltype(cmp)> ready(cmp);

    std::size_t i = 0;
    double now = 0.0;
    double total = 0.0;
    while (i < jobs.size() || !ready.empty()) {
        if (ready.empty()) now = std::max(now, jobs[i].arrival);
        while (i < jobs.size() && jobs[i].arrival <= now) {
            ready.push(jobs[i]);
            ++i;
        }
        const Job job = ready.top();
        ready.pop();
        total += now - job.arrival;
        now += job.duration;
    }
    return total / static_cast<double>(jobs.size());
}

int main() {
    std::cout << "=== Task 1: circular queue ===\n";
    {
        CircularQueue<int> q(3);
        assert(q.empty() && !q.full());
        q.enqueue(1);
        q.enqueue(2);
        q.enqueue(3);
        assert(q.full());
        assert(q.front() == 1 && q.back() == 3);
        assert(q.dequeue() == 1);
        q.enqueue(4);  // wraps around the end of the buffer
        assert(q.front() == 2 && q.back() == 4);
        assert(q.dequeue() == 2);
        assert(q.dequeue() == 3);
        assert(q.dequeue() == 4);
        assert(q.empty());
        std::cout << "full/empty detection and wrap-around verified.\n";
    }

    std::mt19937 rng(2024u);

    std::cout << "\n=== Task 2: grain-silo simulation ===\n";
    {
        const int trucks = 20'000;
        const double serviceTime = 4.0;
        std::ofstream out("lab3_bays.csv");
        out << "bays,avg_wait\n";
        std::cout << std::fixed << std::setprecision(3);
        for (int bays = 1; bays <= 3; ++bays) {
            const double avg = simulateSilo(bays, trucks, serviceTime, rng);
            out << bays << "," << avg << '\n';
            std::cout << "bays = " << bays << " -> average wait = "
                      << avg << " time units\n";
        }
    }

    std::cout << "\n=== Task 3: FIFO vs priority scheduling ===\n";
    {
        const std::vector<Job> jobs = makeJobs(5'000, rng);
        const double fifo = averageWaitFifo(jobs);
        const double prio = averageWaitPriority(jobs);

        std::ofstream out("lab3_policies.csv");
        out << "policy,avg_wait\n";
        out << "FIFO," << fifo << '\n';
        out << "Priority," << prio << '\n';

        std::cout << std::fixed << std::setprecision(3);
        std::cout << "FIFO     average wait = " << fifo << '\n';
        std::cout << "Priority average wait = " << prio << '\n';
    }

    std::cout << "\nWrote lab3_bays.csv and lab3_policies.csv. "
                 "Run: python plot_results.py\n";
    return 0;
}
