#pragma once
#include "models/Models.h"
#include <algorithm>
#include <vector>

struct AVLNodeView { int id, height, balance, left, right; };  // left/right = child ID or -1

// Self-balancing BST keyed by incident ID. Height stays O(log n).
class AVLTree {
    struct Node { Incident d; Node *l = nullptr, *r = nullptr; int h = 1; Node(const Incident& x) : d(x) {} };
    Node* root = nullptr;
    int count = 0;
    long long rotations = 0;

    static int h(Node* n) { return n ? n->h : 0; }
    static void fix(Node* n) { n->h = 1 + std::max(h(n->l), h(n->r)); }
    Node* rotR(Node* y) { Node* x = y->l; y->l = x->r; x->r = y; fix(y); fix(x); ++rotations; return x; }
    Node* rotL(Node* x) { Node* y = x->r; x->r = y->l; y->l = x; fix(x); fix(y); ++rotations; return y; }
    Node* balance(Node* n) {
        fix(n);
        int b = h(n->l) - h(n->r);
        if (b > 1) { if (h(n->l->l) < h(n->l->r)) n->l = rotL(n->l); return rotR(n); }   // LL / LR
        if (b < -1) { if (h(n->r->r) < h(n->r->l)) n->r = rotR(n->r); return rotL(n); }  // RR / RL
        return n;
    }
    Node* insert(Node* n, const Incident& x, bool& ok) {
        if (!n) { ok = true; return new Node(x); }
        if (x.id < n->d.id) n->l = insert(n->l, x, ok);
        else if (x.id > n->d.id) n->r = insert(n->r, x, ok);
        else return n;                        // duplicate ID rejected
        return balance(n);
    }
    Node* erase(Node* n, int id, bool& ok) {
        if (!n) return n;
        if (id < n->d.id) n->l = erase(n->l, id, ok);
        else if (id > n->d.id) n->r = erase(n->r, id, ok);
        else {
            ok = true;
            if (!n->l || !n->r) { Node* c = n->l ? n->l : n->r; delete n; return c; }
            Node* s = n->r; while (s->l) s = s->l;   // in-order successor
            n->d = s->d; bool t = false; n->r = erase(n->r, s->d.id, t);
        }
        return balance(n);
    }
    static void range(Node* n, int lo, int hi, std::vector<Incident*>& out) {
        if (!n) return;
        if (lo < n->d.id) range(n->l, lo, hi, out);   // skip subtrees outside [lo,hi]
        if (lo <= n->d.id && n->d.id <= hi) out.push_back(&n->d);
        if (hi > n->d.id) range(n->r, lo, hi, out);
    }
    static void snap(Node* n, std::vector<AVLNodeView>& out) {
        if (!n) return;
        out.push_back({n->d.id, n->h, h(n->l) - h(n->r), n->l ? n->l->d.id : -1, n->r ? n->r->d.id : -1});
        snap(n->l, out); snap(n->r, out);
    }
    static void destroy(Node* n) { if (n) { destroy(n->l); destroy(n->r); delete n; } }
public:
    AVLTree() = default;
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { destroy(root); }
    bool insert(const Incident& x) { bool ok = false; root = insert(root, x, ok); count += ok; return ok; }
    bool erase(int id) { bool ok = false; root = erase(root, id, ok); count -= ok; return ok; }
    void clear() { destroy(root); root = nullptr; count = 0; rotations = 0; }
    Incident* find(int id) const {
        Node* n = root;
        while (n && n->d.id != id) n = id < n->d.id ? n->l : n->r;
        return n ? &n->d : nullptr;
    }
    std::vector<Incident*> range(int lo, int hi) const { std::vector<Incident*> v; range(root, lo, hi, v); return v; }
    std::vector<Incident*> all() const { return range(-2147483647 - 1, 2147483647); }
    std::vector<AVLNodeView> snapshot() const { std::vector<AVLNodeView> v; snap(root, v); return v; }  // pre-order
    int height() const { return h(root); }
    int size() const { return count; }
    long long rotationCount() const { return rotations; }
};
