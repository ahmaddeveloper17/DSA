// Lab 4: Linked lists - singly, doubly and circular
// Build: g++ -std=c++20 -O2 -Wall -Wextra lab4_linked_lists.cpp -o lab4_linked_lists
// Leak check (if your toolchain supports it):
//   g++ -std=c++20 -g -fsanitize=address lab4_linked_lists.cpp -o lab4_linked_lists
//
// Covers the lab tasks:
//   1. Singly and doubly linked lists with insert/delete/search/traverse/reverse
//   2. Merge two sorted lists
//   3. Circular list used as a music playlist
//   4. Memory management (destructors free every node)
// Writes lab4_benchmark.csv for plot_results.py.

#include <cassert>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// Singly linked list (head + tail for O(1) push_back).
// ---------------------------------------------------------------------------
template <typename T>
class SinglyLinkedList {
    struct Node {
        T data;
        Node* next;
    };

public:
    SinglyLinkedList() = default;
    ~SinglyLinkedList() { clear(); }

    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    bool empty() const { return head_ == nullptr; }
    std::size_t size() const { return size_; }

    void pushFront(const T& value) {
        head_ = new Node{value, head_};
        if (!tail_) tail_ = head_;
        ++size_;
    }

    void pushBack(const T& value) {
        Node* node = new Node{value, nullptr};
        if (tail_) tail_->next = node;
        else head_ = node;
        tail_ = node;
        ++size_;
    }

    bool insertAt(std::size_t index, const T& value) {
        if (index > size_) return false;
        if (index == 0) { pushFront(value); return true; }
        if (index == size_) { pushBack(value); return true; }
        Node* prev = nodeAt(index - 1);
        prev->next = new Node{value, prev->next};
        ++size_;
        return true;
    }

    bool removeValue(const T& value) {
        Node* prev = nullptr;
        Node* cur = head_;
        while (cur && cur->data != value) {
            prev = cur;
            cur = cur->next;
        }
        if (!cur) return false;
        if (prev) prev->next = cur->next;
        else head_ = cur->next;
        if (cur == tail_) tail_ = prev;
        delete cur;
        --size_;
        return true;
    }

    bool contains(const T& value) const {
        for (Node* cur = head_; cur; cur = cur->next)
            if (cur->data == value) return true;
        return false;
    }

    void reverseIterative() {
        Node* prev = nullptr;
        Node* cur = head_;
        tail_ = head_;
        while (cur) {
            Node* next = cur->next;
            cur->next = prev;
            prev = cur;
            cur = next;
        }
        head_ = prev;
    }

    void reverseRecursive() {
        Node* oldHead = head_;
        head_ = reverseRec(head_);
        tail_ = oldHead;
    }

    void makeCycle(std::size_t index) {
        if (size_ == 0) return;
        tail_->next = nodeAt(index);
    }

    void breakCycle() {
        if (tail_) tail_->next = nullptr;
    }

    bool hasCycle() const {
        Node* slow = head_;
        Node* fast = head_;
        while (fast && fast->next) {
            slow = slow->next;
            fast = fast->next->next;
            if (slow == fast) return true;
        }
        return false;
    }

    std::vector<T> toVector() const {
        std::vector<T> values;
        values.reserve(size_);
        for (Node* cur = head_; cur; cur = cur->next) values.push_back(cur->data);
        return values;
    }

    void clear() {
        while (head_) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

private:
    Node* nodeAt(std::size_t index) const {
        Node* cur = head_;
        for (std::size_t i = 0; i < index && cur; ++i) cur = cur->next;
        return cur;
    }

    static Node* reverseRec(Node* node) {
        if (!node || !node->next) return node;
        Node* newHead = reverseRec(node->next);
        node->next->next = node;
        node->next = nullptr;
        return newHead;
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

template <typename T>
void mergeSorted(const SinglyLinkedList<T>& a, const SinglyLinkedList<T>& b,
                 SinglyLinkedList<T>& out) {
    const std::vector<T> va = a.toVector();
    const std::vector<T> vb = b.toVector();
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < va.size() && j < vb.size()) {
        if (va[i] <= vb[j]) out.pushBack(va[i++]);
        else out.pushBack(vb[j++]);
    }
    while (i < va.size()) out.pushBack(va[i++]);
    while (j < vb.size()) out.pushBack(vb[j++]);
}

// ---------------------------------------------------------------------------
// Doubly linked list using two sentinel nodes (head and tail).
// ---------------------------------------------------------------------------
template <typename T>
class DoublyLinkedList {
    struct Node {
        T data{};
        Node* prev = nullptr;
        Node* next = nullptr;
    };

public:
    DoublyLinkedList() {
        head_ = new Node();
        tail_ = new Node();
        head_->next = tail_;
        tail_->prev = head_;
    }

    ~DoublyLinkedList() {
        clear();
        delete head_;
        delete tail_;
    }

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    bool empty() const { return head_->next == tail_; }

    void pushFront(const T& value) { insertBetween(head_, head_->next, value); }
    void pushBack(const T& value) { insertBetween(tail_->prev, tail_, value); }

    bool removeValue(const T& value) {
        for (Node* cur = head_->next; cur != tail_; cur = cur->next) {
            if (cur->data == value) {
                cur->prev->next = cur->next;
                cur->next->prev = cur->prev;
                delete cur;
                return true;
            }
        }
        return false;
    }

    bool contains(const T& value) const {
        for (Node* cur = head_->next; cur != tail_; cur = cur->next)
            if (cur->data == value) return true;
        return false;
    }

    std::vector<T> toVector() const {
        std::vector<T> values;
        for (Node* cur = head_->next; cur != tail_; cur = cur->next)
            values.push_back(cur->data);
        return values;
    }

    void clear() {
        Node* cur = head_->next;
        while (cur != tail_) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_->next = tail_;
        tail_->prev = head_;
    }

private:
    void insertBetween(Node* before, Node* after, const T& value) {
        Node* node = new Node{value, before, after};
        before->next = node;
        after->prev = node;
    }

    Node* head_;
    Node* tail_;
};

// ---------------------------------------------------------------------------
// Circular doubly linked list used as a music playlist.
// ---------------------------------------------------------------------------
class Playlist {
    struct Song {
        std::string title;
        Song* next = nullptr;
        Song* prev = nullptr;
    };

public:
    ~Playlist() { clear(); }

    void add(const std::string& title) {
        Song* song = new Song{title, nullptr, nullptr};
        if (!current_) {
            song->next = song;
            song->prev = song;
            current_ = song;
        } else {
            Song* last = current_->prev;
            song->next = current_;
            song->prev = last;
            last->next = song;
            current_->prev = song;
        }
    }

    std::string nowPlaying() const {
        return current_ ? current_->title : std::string();
    }

    std::string next() {
        if (current_) current_ = current_->next;
        return nowPlaying();
    }

    std::string previous() {
        if (current_) current_ = current_->prev;
        return nowPlaying();
    }

    void clear() {
        if (!current_) return;
        Song* start = current_;
        Song* cur = start;
        do {
            Song* next = cur->next;
            delete cur;
            cur = next;
        } while (cur != start);
        current_ = nullptr;
    }

private:
    Song* current_ = nullptr;
};

// ---------------------------------------------------------------------------
// Benchmark: building and scanning singly vs doubly linked lists.
// ---------------------------------------------------------------------------
template <typename List>
void benchmarkList(std::size_t n, double& buildMs, double& scanMs) {
    List list;
    const auto t0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n; ++i) list.pushBack(static_cast<int>(i));
    const auto t1 = std::chrono::steady_clock::now();

    volatile bool found = list.contains(-1);  // absent -> full scan
    const auto t2 = std::chrono::steady_clock::now();

    buildMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    scanMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    (void)found;
}

void runBenchmark() {
    const std::vector<std::size_t> sizes = {50'000, 100'000, 200'000, 400'000};
    std::ofstream out("lab4_benchmark.csv");
    out << "n,structure,build_ms,scan_ms\n";

    std::cout << "\n=== Benchmark: singly vs doubly linked list ===\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << std::setw(10) << "n" << std::setw(14) << "singly build"
              << std::setw(14) << "singly scan" << std::setw(14)
              << "doubly build" << std::setw(14) << "doubly scan" << '\n';

    for (std::size_t n : sizes) {
        double sb = 0.0, ss = 0.0, db = 0.0, ds = 0.0;
        benchmarkList<SinglyLinkedList<int>>(n, sb, ss);
        benchmarkList<DoublyLinkedList<int>>(n, db, ds);

        out << n << ",singly," << sb << "," << ss << '\n';
        out << n << ",doubly," << db << "," << ds << '\n';

        std::cout << std::setw(10) << n << std::setw(14) << sb
                  << std::setw(14) << ss << std::setw(14) << db
                  << std::setw(14) << ds << '\n';
    }
}

int main() {
    std::cout << "=== Task 1: singly linked list ===\n";
    {
        SinglyLinkedList<int> list;
        list.pushBack(1);
        list.pushBack(2);
        list.pushBack(3);
        list.pushFront(0);
        list.insertAt(2, 99);
        assert((list.toVector() == std::vector<int>{0, 1, 99, 2, 3}));
        assert(list.removeValue(99));
        assert(list.contains(2) && !list.contains(9));
        list.reverseIterative();
        assert((list.toVector() == std::vector<int>{3, 2, 1, 0}));
        list.reverseRecursive();
        assert((list.toVector() == std::vector<int>{0, 1, 2, 3}));
        std::cout << "operations, reverse (iterative + recursive) verified.\n";
    }

    std::cout << "\n=== Task 1: cycle detection (Floyd) ===\n";
    {
        SinglyLinkedList<int> list;
        for (int i = 0; i < 4; ++i) list.pushBack(i);
        assert(!list.hasCycle());
        list.makeCycle(1);
        assert(list.hasCycle());
        list.breakCycle();
        assert(!list.hasCycle());
        std::cout << "cycle created then removed; detection correct.\n";
    }

    std::cout << "\n=== Task 1: doubly linked list with sentinels ===\n";
    {
        DoublyLinkedList<int> list;
        list.pushBack(1);
        list.pushBack(2);
        list.pushBack(3);
        list.pushFront(0);
        assert((list.toVector() == std::vector<int>{0, 1, 2, 3}));
        assert(list.removeValue(2));
        assert((list.toVector() == std::vector<int>{0, 1, 3}));
        std::cout << "doubly linked list operations verified.\n";
    }

    std::cout << "\n=== Task 2: merge two sorted lists ===\n";
    {
        SinglyLinkedList<int> a;
        SinglyLinkedList<int> b;
        for (int v : {1, 3, 5, 7}) a.pushBack(v);
        for (int v : {2, 4, 6, 8}) b.pushBack(v);
        SinglyLinkedList<int> merged;
        mergeSorted(a, b, merged);
        assert((merged.toVector() == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8}));
        std::cout << "merged result: ";
        for (int v : merged.toVector()) std::cout << v << ' ';
        std::cout << '\n';
    }

    std::cout << "\n=== Task 3: circular music playlist ===\n";
    {
        Playlist playlist;
        playlist.add("Song A");
        playlist.add("Song B");
        playlist.add("Song C");
        std::cout << "current: " << playlist.nowPlaying() << '\n';
        for (int i = 0; i < 4; ++i)
            std::cout << "next   : " << playlist.next() << '\n';
        std::cout << "previous: " << playlist.previous() << '\n';
    }

    runBenchmark();

    std::cout << "\nWrote lab4_benchmark.csv. Run: python plot_results.py\n";
    std::cout << "Leak check: rebuild with -fsanitize=address or run under Valgrind.\n";
    return 0;
}
