#pragma once
#include "models/Models.h"
#include <vector>

struct Spanning { std::vector<int> roads; double km = 0; int components = 0; };

class Graph {
    struct Arc { int to, road; };
    std::vector<std::vector<Arc>> out, in;
    double maxSpeed = 0;                       // km per minute; keeps the A* heuristic admissible
    Route search(int s, int t, bool astar) const;
public:
    std::vector<Junction> junctions;
    std::vector<Road> roads;
    int size() const { return (int)junctions.size(); }
    bool valid(int j) const { return j >= 0 && j < size(); }
    double straightKm(int a, int b) const;
    int addJunction(double lat, double lng);
    int addRoad(int a, int b, bool oneWay, double km, double baseMinutes, int traffic = 0, bool closed = false);  // -1 if invalid
    bool updateRoad(int id, bool closed, int traffic, double baseMinutes);
    Route dijkstra(int s, int t) const { return search(s, t, false); }
    Route astar(int s, int t) const { return search(s, t, true); }
    std::vector<double> timesTo(int target) const;          // travel time from every junction to target
    std::vector<int> bfs(int s) const;
    std::vector<int> dfs(int s) const;
    std::vector<std::vector<int>> scc() const;              // Tarjan
    Spanning kruskal() const;
    Spanning prim() const;
    static Graph city(int n, double lat = 31.52, double lng = 74.35);  // synthetic sample city
};
