#pragma once
#include <numeric>
#include <utility>
#include <vector>

// Disjoint Set Union with path halving and union by rank.
class DSU {
    std::vector<int> p, rank;
public:
    explicit DSU(int n) : p(n), rank(n, 0) { std::iota(p.begin(), p.end(), 0); }
    int find(int v) { while (p[v] != v) v = p[v] = p[p[v]]; return v; }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (rank[a] < rank[b]) std::swap(a, b);
        p[b] = a;
        if (rank[a] == rank[b]) ++rank[a];
        return true;
    }
};
