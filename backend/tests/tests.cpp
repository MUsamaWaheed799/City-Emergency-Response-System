#include "services/EmergencySystem.h"
#include "services/Storage.h"
#include "structures/MergeSort.h"
#include "structures/MinHeap.h"
#include <algorithm>   // library routines used only to CHECK our results
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>

static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::cout << "  FAIL line " << __LINE__ << ": " #c "\n"; } } while (0)
static bool throwsCode(int code, const std::function<void()>& f) {
    try { f(); } catch (const ServiceError& e) { return e.code == code; }
    return false;
}
static bool balanced(const AVLTree& t) {
    for (auto& n : t.snapshot()) if (std::abs(n.balance) > 1) return false;
    return true;
}
static Incident inc(int id) { Incident i; i.id = id; return i; }
// Bellman-Ford as an independent reference for shortest times
static double reference(const Graph& g, int s, int t) {
    std::vector<double> d(g.size(), 1e18); d[s] = 0;
    for (int k = 0; k < g.size(); ++k) for (auto& r : g.roads) {
        if (r.closed) continue;
        d[r.to] = std::min(d[r.to], d[r.from] + r.minutes());
        if (!r.oneWay) d[r.from] = std::min(d[r.from], d[r.to] + r.minutes());
    }
    return d[t];
}

static void avl() {
    for (auto order : {std::vector<int>{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}}) {   // LL RR LR RL
        AVLTree t; for (int v : order) t.insert(inc(v));
        CHECK(t.height() == 2 && t.snapshot()[0].id == 2 && t.rotationCount() > 0);
    }
    AVLTree t;
    for (int i = 1; i <= 1000; ++i) CHECK(t.insert(inc(i)));
    CHECK(t.height() <= 14 && balanced(t) && !t.insert(inc(5)) && t.size() == 1000);
    CHECK(t.range(10, 20).size() == 11 && t.range(2000, 3000).empty() && t.find(500) && !t.find(5000));
    for (int i = 2; i <= 1000; i += 2) CHECK(t.erase(i));
    CHECK(balanced(t) && t.size() == 500 && !t.erase(2) && !t.find(2) && t.find(3));
}
static void heaps() {
    MaxHeap h;
    h.push(1, 3, 0, 0); h.push(2, 5, 0, 0); h.push(3, 1, 0, 0); h.push(4, 5, 60, 60);
    Entry e;
    for (int id : {2, 4, 1, 3}) CHECK(h.pop(e) && e.id == id);
    CHECK(!h.pop(e) && !h.top());
    // Aging: severity 1 waiting 81 minutes beats a brand-new severity 5
    h.push(1, 1, 0, 0); h.age(81 * 60); h.push(2, 5, 81 * 60, 81 * 60);
    CHECK(h.top()->id == 1);
    CHECK(h.remove(1) && !h.remove(99) && h.top()->id == 2);
    MinHeap m; for (int v : {5, 1, 4, 2, 3}) m.push(v, v);
    for (int v = 1; v <= 5; ++v) CHECK(m.pop().second == v);
    std::vector<int> a{5, 2, 9, 1, 5, 6}, b = a;
    mergeSort(a, [](int x, int y) { return x < y; }); std::sort(b.begin(), b.end());
    CHECK(a == b);
}
static void graphs() {
    Graph g = Graph::city(100);
    int oneWay = 0; for (auto& r : g.roads) oneWay += r.oneWay;
    CHECK(g.size() == 100 && g.roads.size() >= 250 && oneWay > 0);
    CHECK(Graph::city(1000).size() == 1000 && Graph::city(10000).size() == 10000);
    for (auto p : {std::pair<int, int>{0, 99}, {99, 0}, {9, 90}, {45, 45}, {17, 83}}) {
        Route d = g.dijkstra(p.first, p.second), a = g.astar(p.first, p.second);
        double ref = reference(g, p.first, p.second);
        CHECK(d.found && a.found && std::fabs(d.minutes - ref) < 1e-9 && std::fabs(a.minutes - ref) < 1e-9);
        CHECK(d.path.front() == p.first && d.path.back() == p.second && std::fabs(g.timesTo(p.second)[p.first] - ref) < 1e-9);
    }
    CHECK(g.bfs(0).size() == 100 && g.dfs(0).size() == 100 && g.scc().size() == 1);
    Spanning k = g.kruskal(), p = g.prim();
    CHECK(k.roads.size() == 99 && p.roads.size() == 99 && std::fabs(k.km - p.km) < 1e-9 && k.components == 1);

    Graph d;                                     // directed vs undirected
    for (int i = 0; i < 4; ++i) d.addJunction(0, i * 0.01);
    d.addRoad(0, 1, true, 2, 2); d.addRoad(1, 2, false, 2, 2);
    CHECK(d.dijkstra(0, 2).found && !d.dijkstra(1, 0).found && d.dijkstra(2, 1).found);
    CHECK(!d.astar(0, 3).found && d.bfs(0).size() == 3 && d.dfs(3).size() == 1);   // disconnected
    std::set<std::set<int>> got; for (auto& c : d.scc()) got.insert(std::set<int>(c.begin(), c.end()));
    CHECK((got == std::set<std::set<int>>{{0}, {1, 2}, {3}}));
    CHECK(d.kruskal().components == 2 && d.prim().components == 2);
    CHECK(d.addRoad(0, 9, false, 1, 1) < 0 && d.addRoad(0, 1, false, -1, 1) < 0 && !d.updateRoad(0, false, 3, 2) && !d.updateRoad(0, false, 0, 0));
    d.updateRoad(1, true, 0, 2);
    CHECK(!d.dijkstra(0, 2).found);
    d.updateRoad(1, false, 2, 2);
    CHECK(std::fabs(d.dijkstra(0, 2).minutes - 7.0) < 1e-9);   // heavy traffic x2.5
    Graph e;
    CHECK(!e.dijkstra(0, 0).found && e.bfs(0).empty() && e.dfs(0).empty() && e.scc().empty() && e.prim().roads.empty() && e.kruskal().roads.empty());
}
static void service() {
    EmergencySystem s;
    s.reset(100, false);
    CHECK(s.city->countNodes() == 121 && s.city->children.size() == 4);
    s.addArea("City", "Harbour"); s.addArea("Harbour", "Docks");
    CHECK(s.city->countNodes() == 123 && throwsCode(409, [&] { s.addArea("City", "Harbour"); }));
    s.moveJunction(42, "Docks");
    int a = s.report("Medical", "x", 2, 42), b = s.report("Fire", "y", 5, 7);
    CHECK(s.city->find("Harbour")->sum(s.activePerJunction()) == 1 && s.city->sum(s.activePerJunction()) == 2);
    CHECK(throwsCode(409, [&] { s.report("Fire", "", 3, 1, a); }));
    CHECK(throwsCode(400, [&] { s.report("Fire", "", 9, 1); }) && throwsCode(400, [&] { s.report("Fire", "", 3, 500); }));
    CHECK(throwsCode(400, [&] { s.report("", "", 3, 1); }) && throwsCode(404, [&] { s.removeIncident(999); }));

    auto c = s.candidates(7);
    CHECK(c.size() == 5 && std::fabs(c[0].minutes - s.graph.dijkstra(s.ambulances[c[0].ambulance - 1].location, 7).minutes) < 1e-9);
    CHECK(s.dispatchNext() == b && s.incidents.find(b)->ambulance == c[0].ambulance);
    CHECK(throwsCode(409, [&] { s.assign(c[0].ambulance, a); }) && throwsCode(409, [&] { s.updateAmbulance(c[0].ambulance, 1, true); }));

    // Closing the first road of the active route forces a new route
    Ambulance& u = s.ambulances[c[0].ambulance - 1];
    if (u.route.path.size() > 1) {
        int x = u.route.path[0], y = u.route.path[1];
        for (auto r : std::vector<Road>(s.graph.roads))
            if ((r.from == x && r.to == y) || (!r.oneWay && r.from == y && r.to == x)) CHECK(!s.updateRoad(r.id, true, r.traffic, r.baseMinutes).empty());
        CHECK(u.route.found && u.route.path[1] != y);
    }
    // Isolate the destination: the incident goes back to the queue
    for (auto r : std::vector<Road>(s.graph.roads)) if (r.from == 7 || r.to == 7) s.updateRoad(r.id, true, r.traffic, r.baseMinutes);
    CHECK(s.incidents.find(b)->status == Status::Pending && u.incident == -1 && s.queue.items().size() == 2);
    CHECK(s.dispatchNext() == a);                 // unreachable top call is skipped, not lost
    CHECK(s.queue.items().size() == 1 && s.queue.top()->id == b);
    CHECK(throwsCode(409, [&] { s.dispatch(b); }));
    CHECK(saveState(s, "test_state.json"));
    EmergencySystem t;
    CHECK(loadState(t, "test_state.json"));
    CHECK(t.incidents.size() == 2 && t.queue.items().size() == 1 && t.ambulances.size() == 5 && t.city->countNodes() == 123);
    CHECK(t.graph.roads.size() == s.graph.roads.size() && !t.graph.dijkstra(0, 7).found);
    s.complete(a);
    CHECK(s.incidents.find(a)->status == Status::Completed && throwsCode(409, [&] { s.complete(a); }));
    std::ofstream("test_state.json") << "{broken";
    bool threw = false; try { loadState(t, "test_state.json"); } catch (const std::exception&) { threw = true; }
    CHECK(threw);
    std::remove("test_state.json");
    s.reset(100, false);
    CHECK(throwsCode(409, [&] { s.dispatchNext(); }));
}

int main() {
    std::pair<const char*, void (*)()> suites[] = {{"AVL tree", avl}, {"Heaps and sorting", heaps}, {"Graph algorithms", graphs}, {"Emergency service", service}};
    for (auto& s : suites) { int before = fails; s.second(); std::cout << (fails == before ? "PASS  " : "FAIL  ") << s.first << "\n"; }
    std::cout << checks - fails << " of " << checks << " checks passed\n";
    return fails ? 1 : 0;
}
