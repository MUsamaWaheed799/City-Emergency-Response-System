#include "services/Benchmark.h"
#include "services/EmergencySystem.h"
#include <chrono>
#include <fstream>
#include <functional>

std::vector<Measurement> runBenchmarks(int runs) {
    std::vector<Measurement> out;
    volatile long long sink = 0;                      // stops the optimiser removing work
    for (int n : {100, 1000, 10000}) {
        Graph g = Graph::city(n);
        auto time = [&](const std::string& name, std::function<void()> work, std::function<void()> setup = [] {}) {
            double total = 0, lo = 1e18, hi = 0;
            for (int r = 0; r < runs; ++r) {
                setup();                              // not timed
                auto a = std::chrono::steady_clock::now();
                work();
                double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
                total += ms; if (ms < lo) lo = ms; if (ms > hi) hi = ms;
            }
            out.push_back({n, (int)g.roads.size(), name, runs, total / runs, lo, hi});
        };
        time("Graph creation", [&] { sink = sink + Graph::city(n).size(); });
        AVLTree tree;
        auto fill = [&] { for (int k = 0; k < n; ++k) { Incident i; i.id = (int)((k * 7919LL) % 100003) + 1; tree.insert(i); } };
        time("AVL insert (n records)", fill, [&] { tree.clear(); });
        time("AVL search (n records)", [&] { for (int k = 0; k < n; ++k) sink = sink + (tree.find((int)((k * 7919LL) % 100003) + 1) != nullptr); });
        MaxHeap heap;
        time("Heap push + pop (n records)", [&] {
            for (int k = 0; k < n; ++k) heap.push(k, 1 + k % 5, k, n);
            Entry e; while (heap.pop(e)) sink = sink + e.id;
        });
        time("Dijkstra", [&] { sink = sink + g.dijkstra(0, n - 1).explored; });
        time("A*", [&] { sink = sink + g.astar(0, n - 1).explored; });
        time("BFS", [&] { sink = sink + g.bfs(0).size(); });
        time("DFS", [&] { sink = sink + g.dfs(0).size(); });
        time("Tarjan SCC", [&] { sink = sink + g.scc().size(); });
        time("Prim MST", [&] { sink = sink + g.prim().roads.size(); });
        time("Kruskal MST", [&] { sink = sink + g.kruskal().roads.size(); });
        // Complete decision: age heap, extract, find nearest unit, route, assign
        std::unique_ptr<EmergencySystem> s;
        time("Dispatch decision", [&] { sink = sink + s->dispatchNext(); }, [&] {
            s = std::make_unique<EmergencySystem>();
            s->reset(n, false);
            for (int k = 1; k <= 50; ++k) s->addAmbulance(100 + k, (k * 197) % n, "Bench");
            for (int k = 0; k < 500; ++k) s->report("Medical", "", 1 + k % 5, (k * 131) % n);
        });
    }
    return out;
}

bool writeCsv(const std::vector<Measurement>& m, const std::string& file) {
    std::ofstream o(file);
    o << "junctions,roads,operation,runs,mean_ms,min_ms,max_ms\n";
    for (auto& r : m) o << r.junctions << ',' << r.roads << ",\"" << r.operation << "\"," << r.runs << ',' << r.meanMs << ',' << r.minMs << ',' << r.maxMs << '\n';
    return (bool)o;
}
