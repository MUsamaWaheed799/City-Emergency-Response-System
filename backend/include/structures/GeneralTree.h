#pragma once
#include <memory>
#include <string>
#include <vector>

// General (n-ary) tree: City -> Zones -> Sectors -> Junctions
struct Area {
    std::string name, kind;   // kind: city | zone | sector | junction
    int junction = -1;
    std::vector<std::unique_ptr<Area>> children;
    Area(std::string n, std::string k, int j = -1) : name(std::move(n)), kind(std::move(k)), junction(j) {}
    Area* find(const std::string& n) {                 // depth-first search by name
        if (name == n) return this;
        for (auto& c : children) if (Area* a = c->find(n)) return a;
        return nullptr;
    }
    Area* add(const std::string& n, const std::string& k, int j = -1) {
        children.push_back(std::make_unique<Area>(n, k, j));
        return children.back().get();
    }
    std::unique_ptr<Area> detachJunction(int j) {      // used to move a junction between sectors
        for (size_t i = 0; i < children.size(); ++i) {
            if (children[i]->junction == j) { auto a = std::move(children[i]); children.erase(children.begin() + i); return a; }
            if (auto a = children[i]->detachJunction(j)) return a;
        }
        return nullptr;
    }
    int countNodes() const { int n = 1; for (auto& c : children) n += c->countNodes(); return n; }
    // Sum of per-junction values over this subtree (post-order traversal)
    int sum(const std::vector<int>& perJunction) const {
        int s = junction >= 0 ? perJunction[junction] : 0;
        for (auto& c : children) s += c->sum(perJunction);
        return s;
    }
};
