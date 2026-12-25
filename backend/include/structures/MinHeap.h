#pragma once
#include <utility>
#include <vector>

// Binary min-heap of (key, value), used by Dijkstra, A* and Prim.
class MinHeap {
    std::vector<std::pair<double, int>> a;
public:
    bool empty() const { return a.empty(); }
    void push(double key, int value) {
        size_t i = a.size(); a.push_back({key, value});
        while (i && a[i].first < a[(i - 1) / 2].first) { std::swap(a[i], a[(i - 1) / 2]); i = (i - 1) / 2; }
    }
    std::pair<double, int> pop() {   // caller checks empty()
        auto top = a[0]; a[0] = a.back(); a.pop_back();
        for (size_t i = 0;;) {
            size_t b = i, l = 2 * i + 1, r = l + 1;
            if (l < a.size() && a[l].first < a[b].first) b = l;
            if (r < a.size() && a[r].first < a[b].first) b = r;
            if (b == i) break;
            std::swap(a[i], a[b]); i = b;
        }
        return top;
    }
};
