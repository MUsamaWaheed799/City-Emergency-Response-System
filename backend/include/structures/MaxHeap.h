#pragma once
#include <utility>
#include <vector>

struct Entry { int id, severity; long long arrival, score; };

// Priority queue of pending incidents (binary max-heap in an array).
// score = 100 * severity + 5 * minutes waited.
// Aging: 20 minutes of waiting equals one severity level. A call that arrives more than
// 80 minutes after another can never overtake it, so no call is postponed forever.
class MaxHeap {
    std::vector<Entry> a;
    static bool higher(const Entry& x, const Entry& y) {
        if (x.score != y.score) return x.score > y.score;
        if (x.arrival != y.arrival) return x.arrival < y.arrival;
        return x.id < y.id;
    }
    void up(size_t i) { while (i && higher(a[i], a[(i - 1) / 2])) { std::swap(a[i], a[(i - 1) / 2]); i = (i - 1) / 2; } }
    void down(size_t i) {   // heapify
        for (;;) {
            size_t b = i, l = 2 * i + 1, r = l + 1;
            if (l < a.size() && higher(a[l], a[b])) b = l;
            if (r < a.size() && higher(a[r], a[b])) b = r;
            if (b == i) return;
            std::swap(a[i], a[b]); i = b;
        }
    }
public:
    static long long score(int severity, long long waitSeconds) {
        return severity * 100LL + (waitSeconds > 0 ? waitSeconds / 60 : 0) * 5;
    }
    void push(int id, int severity, long long arrival, long long now) {
        a.push_back({id, severity, arrival, score(severity, now - arrival)}); up(a.size() - 1);
    }
    bool pop(Entry& out) {   // extract highest priority
        if (a.empty()) return false;
        out = a[0]; a[0] = a.back(); a.pop_back();
        if (!a.empty()) down(0);
        return true;
    }
    bool remove(int id) {    // O(n) search + O(log n) repair
        for (size_t i = 0; i < a.size(); ++i) if (a[i].id == id) {
            a[i] = a.back(); a.pop_back();
            if (i < a.size()) { up(i); down(i); }
            return true;
        }
        return false;
    }
    // Recompute every score for the current time, then rebuild bottom-up in O(n).
    void age(long long now) {
        for (auto& e : a) e.score = score(e.severity, now - e.arrival);
        for (size_t i = a.size() / 2; i-- > 0;) down(i);
    }
    void clear() { a.clear(); }
    const Entry* top() const { return a.empty() ? nullptr : &a[0]; }
    const std::vector<Entry>& items() const { return a; }   // array (tree) order
};
