// Lab 2: Stacks - array and linked implementations plus applications
// Build: g++ -std=c++20 -O2 -Wall -Wextra lab2_stacks.cpp -o lab2_stacks
//
// Covers the three lab tasks:
//   1. ArrayStack<T> (dynamic) vs LinkedStack<T>  (with a timing benchmark)
//   2. Infix -> postfix (shunting-yard) and postfix evaluation (5 expressions)
//   3. Undo feature for a small text editor
// Also demonstrates balanced-bracket checking with the stack.
// Writes lab2_stack_benchmark.csv for plot_results.py.

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// Array-based stack with manual dynamic resizing (doubling).
// ---------------------------------------------------------------------------
template <typename T>
class ArrayStack {
public:
    ArrayStack() = default;

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t capacity() const { return data_.size(); }

    void push(const T& value) {
        if (size_ == data_.size()) grow();
        data_[size_++] = value;
    }

    T pop() {
        if (empty()) throw std::underflow_error("ArrayStack: pop on empty stack");
        return data_[--size_];
    }

    T& top() {
        if (empty()) throw std::underflow_error("ArrayStack: top on empty stack");
        return data_[size_ - 1];
    }
    const T& top() const {
        if (empty()) throw std::underflow_error("ArrayStack: top on empty stack");
        return data_[size_ - 1];
    }

private:
    void grow() {
        const std::size_t newCap = data_.empty() ? 1 : data_.size() * 2;
        std::vector<T> bigger(newCap);
        for (std::size_t i = 0; i < size_; ++i) bigger[i] = data_[i];
        data_.swap(bigger);
    }

    std::vector<T> data_;
    std::size_t size_ = 0;
};

// ---------------------------------------------------------------------------
// Linked stack with explicit node ownership.
// ---------------------------------------------------------------------------
template <typename T>
class LinkedStack {
    struct Node {
        T data;
        Node* next;
    };

public:
    LinkedStack() = default;
    ~LinkedStack() { clear(); }

    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    bool empty() const { return head_ == nullptr; }
    std::size_t size() const { return size_; }

    void push(const T& value) {
        head_ = new Node{value, head_};
        ++size_;
    }

    T pop() {
        if (!head_) throw std::underflow_error("LinkedStack: pop on empty stack");
        Node* old = head_;
        head_ = head_->next;
        T value = old->data;
        delete old;
        --size_;
        return value;
    }

    const T& top() const {
        if (!head_) throw std::underflow_error("LinkedStack: top on empty stack");
        return head_->data;
    }

    void clear() {
        while (head_) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        size_ = 0;
    }

private:
    Node* head_ = nullptr;
    std::size_t size_ = 0;
};

// ---------------------------------------------------------------------------
// Application: balanced brackets () [] {}
// ---------------------------------------------------------------------------
bool bracketsMatch(char open, char close) {
    return (open == '(' && close == ')') || (open == '{' && close == '}') ||
           (open == '[' && close == ']');
}

bool balanced(const std::string& text) {
    ArrayStack<char> st;
    for (char c : text) {
        if (c == '(' || c == '{' || c == '[') {
            st.push(c);
        } else if (c == ')' || c == '}' || c == ']') {
            if (st.empty() || !bracketsMatch(st.top(), c)) return false;
            st.pop();
        }
    }
    return st.empty();
}

// ---------------------------------------------------------------------------
// Application: infix -> postfix (shunting-yard) and postfix evaluation
// Supports multi-digit non-negative integers.
// ---------------------------------------------------------------------------
int precedence(char op) {
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    return 0;
}

std::string infixToPostfix(const std::string& expr) {
    ArrayStack<char> ops;
    std::string out;

    for (std::size_t i = 0; i < expr.size(); ++i) {
        const char c = expr[i];
        if (std::isspace(static_cast<unsigned char>(c))) continue;

        if (std::isdigit(static_cast<unsigned char>(c))) {
            while (i < expr.size() &&
                   std::isdigit(static_cast<unsigned char>(expr[i]))) {
                out.push_back(expr[i]);
                ++i;
            }
            out.push_back(' ');
            --i;
        } else if (c == '(') {
            ops.push(c);
        } else if (c == ')') {
            while (!ops.empty() && ops.top() != '(') {
                out.push_back(ops.pop());
                out.push_back(' ');
            }
            if (ops.empty()) throw std::runtime_error("mismatched ')'");
            ops.pop();
        } else {  // operator
            while (!ops.empty() && ops.top() != '(' &&
                   precedence(ops.top()) >= precedence(c)) {
                out.push_back(ops.pop());
                out.push_back(' ');
            }
            ops.push(c);
        }
    }
    while (!ops.empty()) {
        const char op = ops.pop();
        if (op == '(') throw std::runtime_error("mismatched '('");
        out.push_back(op);
        out.push_back(' ');
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

double evalPostfix(const std::string& postfix) {
    ArrayStack<double> st;
    std::istringstream in(postfix);
    std::string token;
    while (in >> token) {
        if (token == "+" || token == "-" || token == "*" || token == "/") {
            if (st.size() < 2) throw std::runtime_error("bad postfix");
            const double b = st.pop();
            const double a = st.pop();
            if (token == "+") st.push(a + b);
            else if (token == "-") st.push(a - b);
            else if (token == "*") st.push(a * b);
            else {
                if (b == 0.0) throw std::runtime_error("division by zero");
                st.push(a / b);
            }
        } else {
            st.push(std::stod(token));
        }
    }
    if (st.size() != 1) throw std::runtime_error("bad postfix");
    return st.pop();
}

// ---------------------------------------------------------------------------
// Application: undo for a simple text editor
// ---------------------------------------------------------------------------
class TextEditor {
public:
    void type(const std::string& text) {
        history_.push(current_);
        current_ += text;
    }

    void erase(std::size_t count) {
        if (count > current_.size()) count = current_.size();
        history_.push(current_);
        current_.erase(current_.size() - count);
    }

    bool undo() {
        if (history_.empty()) return false;
        current_ = history_.pop();
        return true;
    }

    const std::string& text() const { return current_; }

private:
    std::string current_;
    ArrayStack<std::string> history_;
};

// ---------------------------------------------------------------------------
// Benchmark helpers
// ---------------------------------------------------------------------------
template <typename Stack>
void benchmarkStack(std::size_t n, double& pushMs, double& popMs) {
    Stack s;
    const auto t0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n; ++i) s.push(static_cast<int>(i));
    const auto t1 = std::chrono::steady_clock::now();

    volatile long long sink = 0;
    for (std::size_t i = 0; i < n; ++i) sink = sink + s.pop();
    const auto t2 = std::chrono::steady_clock::now();

    pushMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    popMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    (void)sink;
}

void runBenchmark() {
    const std::vector<std::size_t> sizes = {100'000, 200'000, 400'000,
                                            800'000, 1'600'000};
    std::ofstream out("lab2_stack_benchmark.csv");
    out << "n,structure,push_ms,pop_ms\n";

    std::cout << "\n=== Task 1: ArrayStack vs LinkedStack benchmark ===\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << std::setw(10) << "n" << std::setw(14) << "array push"
              << std::setw(14) << "array pop" << std::setw(14) << "linked push"
              << std::setw(14) << "linked pop" << '\n';

    for (std::size_t n : sizes) {
        double ap = 0.0, apop = 0.0, lp = 0.0, lpop = 0.0;
        benchmarkStack<ArrayStack<int>>(n, ap, apop);
        benchmarkStack<LinkedStack<int>>(n, lp, lpop);

        out << n << ",array," << ap << "," << apop << '\n';
        out << n << ",linked," << lp << "," << lpop << '\n';

        std::cout << std::setw(10) << n << std::setw(14) << ap
                  << std::setw(14) << apop << std::setw(14) << lp
                  << std::setw(14) << lpop << '\n';
    }
}

int main() {
    std::cout << "=== Task 1: stack implementations ===\n";
    {
        ArrayStack<int> as;
        LinkedStack<int> ls;
        for (int i = 1; i <= 5; ++i) {
            as.push(i);
            ls.push(i);
        }
        assert(as.size() == 5 && ls.size() == 5);
        for (int expected = 5; expected >= 1; --expected) {
            assert(as.pop() == expected);
            assert(ls.pop() == expected);
        }
        assert(as.empty() && ls.empty());
        std::cout << "ArrayStack and LinkedStack agree on LIFO order (size 5).\n";
    }

    std::cout << "\n=== Balanced brackets ===\n";
    const std::vector<std::pair<std::string, bool>> bracketTests = {
        {"()", true},        {"{[()]}", true},   {"([)]", false},
        {"(((", false},      {"", true},         {"a{b[c]d}e", true},
        {"]", false},        {"(a+b)*(c-d)", true}};
    for (const auto& [text, expected] : bracketTests) {
        const bool got = balanced(text);
        assert(got == expected);
        std::cout << std::setw(14) << (text.empty() ? "\"\"" : text)
                  << " -> " << (got ? "balanced" : "unbalanced") << '\n';
    }

    std::cout << "\n=== Task 2: infix -> postfix -> value ===\n";
    const std::vector<std::pair<std::string, double>> expressions = {
        {"3 + 4 * 2 / ( 1 - 5 )", 1.0},
        {"(1 + 2) * (3 + 4)", 21.0},
        {"10 + 20 * 30", 610.0},
        {"((2 + 3) * 4) - 5", 15.0},
        {"100 / ( 5 + 5 ) * 2", 20.0}};
    for (const auto& [infix, expected] : expressions) {
        const std::string postfix = infixToPostfix(infix);
        const double value = evalPostfix(postfix);
        assert(std::fabs(value - expected) < 1e-9);
        std::cout << infix << "\n    postfix: " << postfix
                  << "\n    value:   " << value << '\n';
    }

    std::cout << "\n=== Task 3: undo in a text editor ===\n";
    {
        TextEditor editor;
        editor.type("Hello");
        editor.type(", world");
        editor.erase(7);
        editor.type("!");
        std::cout << "after edits : \"" << editor.text() << "\"\n";
        assert(editor.text() == "Hello!");
        while (editor.undo()) {
            std::cout << "after undo  : \"" << editor.text() << "\"\n";
        }
        assert(editor.text().empty());
    }

    runBenchmark();

    std::cout << "\nWrote lab2_stack_benchmark.csv. "
                 "Run: python plot_results.py\n";
    return 0;
}
