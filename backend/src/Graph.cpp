#include "algorithms/Graph.h"
#include "structures/DSU.h"
#include "structures/MergeSort.h"
#include "structures/MinHeap.h"
#include <algorithm>
#include <cmath>
#include <limits>

static const double INF = std::numeric_limits<double>::infinity();

double Graph::straightKm(int a, int b) const {   // haversine
    const double R = 6371.0, D = 3.14159265358979323846 / 180;
    const Junction &p = junctions[a], &q = junctions[b];
    double sa = std::sin((q.lat - p.lat) * D / 2), so = std::sin((q.lng - p.lng) * D / 2);
    double h = sa * sa + std::cos(p.lat * D) * std::cos(q.lat * D) * so * so;
    return 2 * R * std::asin(std::sqrt(h));
}

int Graph::addJunction(double lat, double lng) {
    junctions.push_back({size(), lat, lng}); out.emplace_back(); in.emplace_back();
    return size() - 1;
}

int Graph::addRoad(int a, int b, bool oneWay, double km, double baseMinutes, int traffic, bool closed) {
    if (!valid(a) || !valid(b) || a == b || !(km > 0) || !(baseMinutes > 0) || traffic < 0 || traffic > 2) return -1;
    int id = (int)roads.size();
    roads.push_back({id, a, b, oneWay, km, baseMinutes, traffic, closed});
    out[a].push_back({b, id}); in[b].push_back({a, id});
    if (!oneWay) { out[b].push_back({a, id}); in[a].push_back({b, id}); }
    maxSpeed = std::max(maxSpeed, straightKm(a, b) / baseMinutes);
    return id;
}

bool Graph::updateRoad(int id, bool closed, int traffic, double baseMinutes) {
    if (id < 0 || id >= (int)roads.size() || traffic < 0 || traffic > 2 || !(baseMinutes > 0) || baseMinutes > 10000) return false;
    Road& r = roads[id];
    r.closed = closed; r.traffic = traffic; r.baseMinutes = baseMinutes;
    maxSpeed = std::max(maxSpeed, straightKm(r.from, r.to) / baseMinutes);
    return true;
}

// Dijkstra (heuristic 0) and A* (straight-line distance / fastest speed) share one cost model: minutes.
Route Graph::search(int s, int t, bool astar) const {
    Route res;
    if (!valid(s) || !valid(t)) return res;
    std::vector<double> g(size(), INF);
    std::vector<int> prev(size(), -1), via(size(), -1);
    std::vector<char> done(size(), 0);
    MinHeap q; g[s] = 0; q.push(0, s);
    while (!q.empty()) {
        int u = q.pop().second;
        if (done[u]) continue;                 // stale heap entry
        done[u] = 1; ++res.explored;
        if (u == t) break;
        for (const Arc& e : out[u]) {
            const Road& r = roads[e.road];
            double ng = g[u] + r.minutes();
            if (!r.closed && !done[e.to] && ng < g[e.to]) {
                g[e.to] = ng; prev[e.to] = u; via[e.to] = e.road;
                double h = astar && maxSpeed > 0 ? straightKm(e.to, t) / maxSpeed : 0;
                q.push(ng + h, e.to);
            }
        }
    }
    if (g[t] == INF) return res;
    res.found = true; res.minutes = g[t];
    for (int v = t; v != -1; v = prev[v]) { res.path.push_back(v); if (via[v] >= 0) res.km += roads[via[v]].km; }
    std::reverse(res.path.begin(), res.path.end());
    return res;
}

// One Dijkstra on reversed arcs finds the travel time of EVERY ambulance to the incident.
std::vector<double> Graph::timesTo(int t) const {
    std::vector<double> d(size(), INF);
    if (!valid(t)) return d;
    MinHeap q; d[t] = 0; q.push(0, t);
    while (!q.empty()) {
        auto [du, u] = q.pop();
        if (du > d[u]) continue;
        for (const Arc& e : in[u]) {
            const Road& r = roads[e.road];
            if (!r.closed && du + r.minutes() < d[e.to]) { d[e.to] = du + r.minutes(); q.push(d[e.to], e.to); }
        }
    }
    return d;
}

std::vector<int> Graph::bfs(int s) const {
    std::vector<int> order;
    if (!valid(s)) return order;
    std::vector<char> seen(size(), 0);
    order.push_back(s); seen[s] = 1;
    for (size_t i = 0; i < order.size(); ++i)      // the vector doubles as the queue
        for (const Arc& e : out[order[i]])
            if (!roads[e.road].closed && !seen[e.to]) { seen[e.to] = 1; order.push_back(e.to); }
    return order;
}

std::vector<int> Graph::dfs(int s) const {         // iterative: safe on large graphs
    std::vector<int> order;
    if (!valid(s)) return order;
    std::vector<char> seen(size(), 0);
    std::vector<int> st{s};
    while (!st.empty()) {
        int u = st.back(); st.pop_back();
        if (seen[u]) continue;
        seen[u] = 1; order.push_back(u);
        for (const Arc& e : out[u]) if (!roads[e.road].closed && !seen[e.to]) st.push_back(e.to);
    }
    return order;
}

// Tarjan's algorithm with an explicit call stack (no recursion).
std::vector<std::vector<int>> Graph::scc() const {
    std::vector<int> idx(size(), -1), low(size()), st;
    std::vector<size_t> next(size(), 0);
    std::vector<char> on(size(), 0);
    std::vector<std::vector<int>> res;
    int n = 0;
    for (int root = 0; root < size(); ++root) {
        if (idx[root] >= 0) continue;
        std::vector<int> call{root};
        while (!call.empty()) {
            int u = call.back();
            if (idx[u] < 0) { idx[u] = low[u] = n++; st.push_back(u); on[u] = 1; }
            if (next[u] < out[u].size()) {
                Arc e = out[u][next[u]++];
                if (roads[e.road].closed) continue;
                if (idx[e.to] < 0) call.push_back(e.to);
                else if (on[e.to]) low[u] = std::min(low[u], idx[e.to]);
                continue;
            }
            call.pop_back();
            if (!call.empty()) low[call.back()] = std::min(low[call.back()], low[u]);
            if (low[u] == idx[u]) {              // u is the root of a component
                res.emplace_back(); int v;
                do { v = st.back(); st.pop_back(); on[v] = 0; res.back().push_back(v); } while (v != u);
            }
        }
    }
    return res;
}

// Backup radio network: every road corridor is a possible undirected link, cost = length (km).
// Road closures and traffic do not affect radio links.
Spanning Graph::kruskal() const {
    Spanning res;
    std::vector<int> e(roads.size());
    for (size_t i = 0; i < e.size(); ++i) e[i] = (int)i;
    mergeSort(e, [&](int a, int b) { return roads[a].km < roads[b].km; });
    DSU dsu(size());
    for (int id : e) if (dsu.unite(roads[id].from, roads[id].to)) { res.roads.push_back(id); res.km += roads[id].km; }
    res.components = size() - (int)res.roads.size();
    return res;
}

Spanning Graph::prim() const {
    Spanning res;
    std::vector<std::vector<int>> adj(size());
    for (const Road& r : roads) { adj[r.from].push_back(r.id); adj[r.to].push_back(r.id); }
    std::vector<char> in_(size(), 0);
    std::vector<double> best(size(), INF);
    std::vector<int> link(size(), -1);
    for (int s = 0; s < size(); ++s) {         // restart per component (spanning forest)
        if (in_[s]) continue;
        ++res.components;
        MinHeap q; best[s] = 0; q.push(0, s);
        while (!q.empty()) {
            int u = q.pop().second;
            if (in_[u]) continue;
            in_[u] = 1;
            if (link[u] >= 0) { res.roads.push_back(link[u]); res.km += roads[link[u]].km; }
            for (int id : adj[u]) {
                int v = roads[id].from == u ? roads[id].to : roads[id].from;
                if (!in_[v] && roads[id].km < best[v]) { best[v] = roads[id].km; link[v] = id; q.push(best[v], v); }
            }
        }
    }
    return res;
}

// Grid with one diagonal per block. n=100 gives 100 junctions and 261 roads.
// Grid streets are two-way (the city stays strongly connected); most diagonals are one-way.
Graph Graph::city(int n, double lat, double lng) {
    Graph g;
    int cols = (int)std::ceil(std::sqrt((double)n));
    for (int i = 0; i < n; ++i) {
        int r = i / cols, c = i % cols;
        g.addJunction(lat + (r - cols / 2.0) * 0.006 + ((i * 37) % 11 - 5) * 0.00018,
                      lng + (c - cols / 2.0) * 0.007 + ((i * 53) % 13 - 6) * 0.00018);
    }
    auto link = [&](int a, int b, bool oneWay) {
        double km = g.straightKm(a, b) * (1.0 + ((a + b) % 4) * 0.05);     // never shorter than a straight line
        double speed = 0.5 + ((a * 7 + b * 3) % 5) * 0.07;                 // 30 to 47 km/h
        g.addRoad(a, b, oneWay, km, km / speed, (a * 13 + b) % 17 == 0 ? 2 : (a + b * 5) % 7 == 0 ? 1 : 0);
    };
    for (int i = 0; i < n; ++i) {
        int c = i % cols;
        if (c + 1 < cols && i + 1 < n) link(i, i + 1, false);
        if (i + cols < n) link(i, i + cols, false);
        if (c + 1 < cols && i + cols + 1 < n) {
            if (i % 3 == 0) link(i, i + cols + 1, false);
            else if (i % 3 == 1) link(i, i + cols + 1, true);
            else link(i + cols + 1, i, true);
        }
    }
    return g;
}
