#include "api/Api.h"
#include "services/Storage.h"
#include "structures/MergeSort.h"
#include "json.hpp"
#include <chrono>
#include <cmath>
#include <functional>
using json = nlohmann::json;
using Req = httplib::Request;

// ---- JSON views ------------------------------------------------------------
static json routeJson(const Route& r) { return {{"found", r.found}, {"path", r.path}, {"minutes", r.minutes}, {"km", r.km}, {"explored", r.explored}}; }
static json incidentJson(const Incident& i, long long now) {
    static const char* st[] = {"Pending", "Dispatched", "Completed"};
    long long end = i.status == Status::Pending ? now : i.dispatched;
    return {{"id", i.id}, {"type", i.type}, {"description", i.desc}, {"severity", i.severity}, {"junction", i.junction}, {"created", i.created},
            {"waitingMinutes", (end - i.created) / 60}, {"status", st[(int)i.status]}, {"ambulance", i.ambulance}};
}
static json ambulanceJson(const Ambulance& a) {
    return {{"id", a.id}, {"callsign", a.callsign}, {"junction", a.location}, {"onDuty", a.onDuty}, {"available", a.available()},
            {"status", a.incident >= 0 ? "Responding" : a.onDuty ? "Available" : "Busy"}, {"incident", a.incident},
            {"destination", a.incident >= 0 && !a.route.path.empty() ? a.route.path.back() : -1}, {"route", routeJson(a.route)}};
}
static json areaJson(const Area& a, const std::vector<int>& active) {
    json j = {{"name", a.name}, {"kind", a.kind}, {"junction", a.junction}, {"active", a.sum(active)}, {"children", json::array()}};
    for (auto& c : a.children) j["children"].push_back(areaJson(*c, active));
    return j;
}
static json changesJson(const std::vector<RouteChange>& v) {
    json j = json::array();
    for (auto& c : v) j.push_back({{"ambulance", c.ambulance}, {"incident", c.incident}, {"outcome", c.outcome}, {"minutes", c.minutes}});
    return j;
}

// ---- request helpers -------------------------------------------------------
static json body(const Req& q) {
    if (q.body.empty()) return json::object();
    json j = json::parse(q.body, nullptr, false);
    if (j.is_discarded() || !j.is_object()) throw ServiceError(400, "Request body must be a JSON object");
    return j;
}
static int asInt(const json& j, const std::string& key) {
    if (!j.contains(key) || !j[key].is_number_integer()) throw ServiceError(400, "'" + key + "' must be a whole number");
    double v = j[key].get<double>();
    if (v < -2147483647.0 || v > 2147483647.0) throw ServiceError(400, "'" + key + "' is out of range");
    return j[key].get<int>();
}
static std::string asText(const json& j, const std::string& key) {
    if (!j.contains(key) || !j[key].is_string()) throw ServiceError(400, "'" + key + "' must be text");
    return j[key].get<std::string>();
}
static int number(const std::string& s) {
    try { size_t used = 0; int v = std::stoi(s, &used); if (used == s.size()) return v; } catch (const std::exception&) {}
    throw ServiceError(400, "'" + s + "' is not a valid number");
}
static double timed(const std::function<void()>& work, int runs = 1) {   // mean milliseconds
    auto a = std::chrono::steady_clock::now();
    for (int i = 0; i < runs; ++i) work();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / runs;
}

void registerRoutes(httplib::Server& server, ApiContext& ctx) {
    EmergencySystem& s = ctx.system;
    using Fn = std::function<json(const Req&)>;
    // Wraps a handler with locking, error handling and persistence.
    auto wrap = [&ctx](Fn fn, bool changes, int okStatus) {
        return [&ctx, fn, changes, okStatus](const Req& q, httplib::Response& res) {
            json out; int status = okStatus;
            try {
                // Only JSON writes are accepted, so other web pages cannot post to this local server
                if (q.method != "GET" && q.get_header_value("Content-Type").rfind("application/json", 0) != 0)
                    throw ServiceError(415, "Content-Type must be application/json");
                std::lock_guard<std::mutex> guard(ctx.lock);
                out = fn(q);
                if (changes && !saveState(ctx.system, ctx.dataFile)) throw ServiceError(500, "Change made, but it could not be saved to disk");
            } catch (const ServiceError& e) { status = e.code; out = {{"error", e.what()}}; }
              catch (const json::exception&) { status = 400; out = {{"error", "Invalid JSON value"}}; }
              catch (const std::exception& e) { status = 500; out = {{"error", e.what()}}; }
            res.status = status;
            res.set_content(out.dump(-1, ' ', false, json::error_handler_t::replace), "application/json");
        };
    };
    auto get = [&](const char* p, Fn f) { server.Get(p, wrap(f, false, 200)); };
    auto post = [&](const char* p, Fn f, bool changes = true, int status = 200) { server.Post(p, wrap(f, changes, status)); };

    get("/api/health", [&](const Req&) { return json{{"ok", true}, {"clockOffsetMinutes", s.clockOffset()}}; });
    get("/api/dashboard", [&](const Req&) {
        int active = 0, critical = 0, closed = 0, avail = 0, busy = 0, dispatched = 0;
        double wait = 0;
        std::vector<int> bySeverity(5, 0), byStatus(3, 0);
        for (auto* i : s.incidents.all()) {
            ++byStatus[(int)i->status];
            if (i->status != Status::Completed) { ++active; ++bySeverity[i->severity - 1]; critical += i->severity == 5; }
            if (i->dispatched) { wait += (i->dispatched - i->created) / 60.0; ++dispatched; }
        }
        for (auto& r : s.graph.roads) closed += r.closed;
        for (auto& a : s.ambulances) { avail += a.available(); busy += !a.available(); }
        json events = json::array();
        for (size_t k = s.events.size(); k-- > 0 && events.size() < 10;) events.push_back({{"time", s.events[k].time}, {"kind", s.events[k].kind}, {"text", s.events[k].text}});
        return json{{"junctions", s.graph.size()}, {"roads", s.graph.roads.size()}, {"activeIncidents", active}, {"availableAmbulances", avail},
                    {"busyAmbulances", busy}, {"criticalIncidents", critical}, {"closedRoads", closed},
                    {"averageDispatchMinutes", dispatched ? json(wait / dispatched) : json(nullptr)},
                    {"bySeverity", bySeverity}, {"byStatus", byStatus}, {"events", events}};
    });
    get("/api/junctions", [&](const Req&) {
        json j = json::array();
        for (auto& n : s.graph.junctions) j.push_back({{"id", n.id}, {"lat", n.lat}, {"lng", n.lng}});
        return j;
    });
    get("/api/roads", [&](const Req&) {
        json j = json::array();
        for (auto& r : s.graph.roads) j.push_back({{"id", r.id}, {"from", r.from}, {"to", r.to}, {"oneWay", r.oneWay}, {"km", r.km},
            {"baseMinutes", r.baseMinutes}, {"minutes", r.minutes()}, {"traffic", r.traffic}, {"closed", r.closed}});
        return j;
    });

    // ---- incidents ----
    get("/api/incidents", [&](const Req& q) {
        int lo = q.has_param("from") ? number(q.get_param_value("from")) : 0;
        int hi = q.has_param("to") ? number(q.get_param_value("to")) : 2147483647;
        if (lo > hi) throw ServiceError(400, "'from' must not exceed 'to'");
        json j = json::array();
        for (auto* i : s.incidents.range(lo, hi)) j.push_back(incidentJson(*i, s.now()));
        return j;
    });
    get(R"(/api/incidents/(\d+))", [&](const Req& q) { return incidentJson(s.incident(number(q.matches[1])), s.now()); });
    post("/api/incidents", [&](const Req& q) {
        json b = body(q);
        int id = s.report(asText(b, "type"), asText(b, "description"), asInt(b, "severity"), asInt(b, "junction"), b.contains("id") ? asInt(b, "id") : 0);
        return incidentJson(s.incident(id), s.now());
    }, true, 201);
    post("/api/incidents/burst", [&](const Req& q) {      // many calls arriving together
        int count = asInt(body(q), "count");
        if (count < 1 || count > 50) throw ServiceError(400, "Count must be 1 to 50");
        const char* types[] = {"Medical", "Road accident", "Fire"};
        unsigned seed = (unsigned)s.now() + s.incidents.size() * 2654435761u;
        auto rnd = [&](int m) { seed = seed * 1103515245u + 12345u; return (int)((seed >> 16) % m); };
        json ids = json::array();
        for (int k = 0; k < count; ++k) ids.push_back(s.report(types[rnd(3)], "Simulated call", 1 + rnd(5), rnd(s.graph.size())));
        return json{{"ids", ids}};
    }, true, 201);
    server.Put(R"(/api/incidents/(\d+))", wrap([&](const Req& q) {
        json b = body(q); int id = number(q.matches[1]);
        s.updateIncident(id, asText(b, "type"), asText(b, "description"), asInt(b, "severity"), asInt(b, "junction"));
        return incidentJson(s.incident(id), s.now());
    }, true, 200));
    server.Delete(R"(/api/incidents/(\d+))", wrap([&](const Req& q) { s.removeIncident(number(q.matches[1])); return json{{"deleted", true}}; }, true, 200));
    post(R"(/api/incidents/(\d+)/complete)", [&](const Req& q) { s.complete(number(q.matches[1])); return json{{"completed", true}}; });
    get("/api/avl", [&](const Req&) {
        json nodes = json::array();
        for (auto& n : s.incidents.snapshot()) nodes.push_back({{"id", n.id}, {"height", n.height}, {"balance", n.balance}, {"left", n.left}, {"right", n.right}});
        return json{{"size", s.incidents.size()}, {"height", s.incidents.height()}, {"rotations", s.incidents.rotationCount()}, {"nodes", nodes}};
    });

    // ---- priority queue ----
    get("/api/queue", [&](const Req&) {
        s.queue.age(s.now());
        auto view = [&](const Entry& e) { return json{{"id", e.id}, {"severity", e.severity}, {"score", e.score},
            {"waitingMinutes", (s.now() - e.arrival) / 60}, {"type", s.incident(e.id).type}}; };
        json heap = json::array(), order = json::array();
        for (auto& e : s.queue.items()) heap.push_back(view(e));
        MaxHeap copy = s.queue; Entry e;
        while (copy.pop(e)) order.push_back(view(e));     // repeated extraction = priority order
        return json{{"heap", heap}, {"order", order}, {"clockOffsetMinutes", s.clockOffset()}};
    });
    post("/api/queue/advance", [&](const Req& q) { s.advanceClock(asInt(body(q), "minutes")); return json{{"clockOffsetMinutes", s.clockOffset()}}; }, false);

    // ---- hierarchy ----
    get("/api/hierarchy", [&](const Req&) { return json{{"nodes", s.city->countNodes()}, {"root", areaJson(*s.city, s.activePerJunction())}}; });
    get("/api/hierarchy/search", [&](const Req& q) {
        Area* a = s.city->find(q.get_param_value("name"));
        if (!a) throw ServiceError(404, "No area with that exact name");
        auto active = s.activePerJunction();
        return json{{"name", a->name}, {"kind", a->kind}, {"nodes", a->countNodes()}, {"active", a->sum(active)}};
    });
    post("/api/hierarchy", [&](const Req& q) { json b = body(q); s.addArea(asText(b, "parent"), asText(b, "name")); return json{{"added", true}}; }, true, 201);
    post("/api/hierarchy/move", [&](const Req& q) { json b = body(q); s.moveJunction(asInt(b, "junction"), asText(b, "sector")); return json{{"moved", true}}; });

    // ---- ambulances and dispatch ----
    get("/api/ambulances", [&](const Req&) { json j = json::array(); for (auto& a : s.ambulances) j.push_back(ambulanceJson(a)); return j; });
    get("/api/ambulances/nearest", [&](const Req& q) {
        json j = json::array();
        int junction = number(q.get_param_value("junction"));
        for (auto& c : s.candidates(junction))
            for (auto& a : s.ambulances)
                if (a.id == c.ambulance) j.push_back({{"ambulance", c.ambulance}, {"minutes", c.minutes}, {"route", s.graph.astar(a.location, junction).path}});
        return j;
    });
    post("/api/ambulances", [&](const Req& q) { json b = body(q); s.addAmbulance(asInt(b, "id"), asInt(b, "junction"), asText(b, "callsign")); return json{{"added", true}}; }, true, 201);
    server.Put(R"(/api/ambulances/(\d+))", wrap([&](const Req& q) {
        json b = body(q);
        if (!b.contains("onDuty") || !b["onDuty"].is_boolean()) throw ServiceError(400, "'onDuty' must be true or false");
        s.updateAmbulance(number(q.matches[1]), asInt(b, "junction"), b["onDuty"].get<bool>());
        return json{{"updated", true}};
    }, true, 200));
    server.Delete(R"(/api/ambulances/(\d+))", wrap([&](const Req& q) { s.removeAmbulance(number(q.matches[1])); return json{{"deleted", true}}; }, true, 200));
    post("/api/assign", [&](const Req& q) { json b = body(q); s.assign(asInt(b, "ambulanceId"), asInt(b, "incidentId")); return json{{"assigned", true}}; });
    post("/api/dispatch", [&](const Req& q) {
        json b = body(q); int incident = 0;
        double ms = timed([&] {
            if (b.contains("incidentId")) { incident = asInt(b, "incidentId"); s.dispatch(incident); }
            else incident = s.dispatchNext();
        });
        int amb = s.incident(incident).ambulance;
        for (auto& a : s.ambulances) if (a.id == amb) return json{{"incident", incident}, {"ambulance", amb}, {"route", routeJson(a.route)}, {"decisionMs", ms}};
        throw ServiceError(500, "Dispatch failed");
    });
    post("/api/dispatch/all", [&](const Req&) {
        json list = json::array();
        double ms = timed([&] {
            for (;;) {
                try { int id = s.dispatchNext(); list.push_back({{"incident", id}, {"ambulance", s.incident(id).ambulance}}); }
                catch (const ServiceError&) { break; }
            }
        });
        return json{{"dispatched", list}, {"decisionMs", ms}};
    });

    // ---- routing and graph algorithms ----
    auto runRoute = [&](const json& b, bool astar) {
        int from = asInt(b, "from"), to = asInt(b, "to");
        if (!s.graph.valid(from) || !s.graph.valid(to)) throw ServiceError(400, "Junction out of range");
        Route r;
        double ms = timed([&] { r = astar ? s.graph.astar(from, to) : s.graph.dijkstra(from, to); }, 20);
        json j = routeJson(r);
        j["algorithm"] = astar ? "A*" : "Dijkstra"; j["ms"] = ms; j["runs"] = 20;
        return j;
    };
    post("/api/route", [&, runRoute](const Req& q) { json b = body(q); return json::array({runRoute(b, false), runRoute(b, true)}); }, false);
    post("/api/route/dijkstra", [runRoute](const Req& q) { return runRoute(body(q), false); }, false);
    post("/api/route/astar", [runRoute](const Req& q) { return runRoute(body(q), true); }, false);
    auto traversal = [&](bool breadth) {
        return [&, breadth](const Req& q) {
            int start = asInt(body(q), "start");
            if (!s.graph.valid(start)) throw ServiceError(400, "Junction out of range");
            std::vector<int> order;
            double ms = timed([&] { order = breadth ? s.graph.bfs(start) : s.graph.dfs(start); });
            std::vector<char> seen(s.graph.size(), 0);
            for (int v : order) seen[v] = 1;
            std::vector<int> missing;
            for (int v = 0; v < s.graph.size(); ++v) if (!seen[v]) missing.push_back(v);
            return json{{"order", order}, {"unreachable", missing}, {"ms", ms}};
        };
    };
    post("/api/graph/bfs", traversal(true), false);
    post("/api/graph/dfs", traversal(false), false);
    post("/api/graph/scc", [&](const Req&) {
        std::vector<std::vector<int>> c;
        double ms = timed([&] { c = s.graph.scc(); });
        mergeSort(c, [](const std::vector<int>& a, const std::vector<int>& b) { return a.size() > b.size(); });
        return json{{"components", c}, {"ms", ms}};
    }, false);
    post(R"(/api/roads/(\d+))", [&](const Req& q) {
        json b = body(q); int id = number(q.matches[1]);
        if (id >= (int)s.graph.roads.size()) throw ServiceError(404, "Road not found");
        const Road r = s.graph.roads[id];
        if (b.contains("closed") && !b["closed"].is_boolean()) throw ServiceError(400, "'closed' must be true or false");
        if (b.contains("baseMinutes") && !b["baseMinutes"].is_number()) throw ServiceError(400, "'baseMinutes' must be a number");
        auto changes = s.updateRoad(id, b.value("closed", r.closed), b.contains("traffic") ? asInt(b, "traffic") : r.traffic, b.value("baseMinutes", r.baseMinutes));
        return json{{"affected", changesJson(changes)}};
    });
    auto mst = [&](bool usePrim) {
        return [&, usePrim](const Req&) {
            Spanning r;
            double ms = timed([&] { r = usePrim ? s.graph.prim() : s.graph.kruskal(); });
            return json{{"algorithm", usePrim ? "Prim" : "Kruskal"}, {"roads", r.roads}, {"totalKm", r.km}, {"edges", r.roads.size()}, {"components", r.components}, {"ms", ms}};
        };
    };
    post("/api/mst/prim", mst(true), false);
    post("/api/mst/kruskal", mst(false), false);

    // ---- performance (runs on private data, so it does not take the system lock) ----
    auto perf = [&ctx] {
        json j = json::array();
        for (auto& m : ctx.benchmarks) j.push_back({{"junctions", m.junctions}, {"roads", m.roads}, {"operation", m.operation}, {"runs", m.runs}, {"meanMs", m.meanMs}, {"minMs", m.minMs}, {"maxMs", m.maxMs}});
        return json{{"status", ctx.benchmarks.empty() ? "pending" : "complete"}, {"results", j}};
    };
    server.Get("/api/performance", [&ctx, perf](const Req&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(ctx.benchLock);
        res.set_content(perf().dump(), "application/json");
    });
    server.Post("/api/performance/run", [&ctx, perf](const Req& q, httplib::Response& res) {
        if (q.get_header_value("Content-Type").rfind("application/json", 0) != 0) { res.status = 415; return; }
        std::lock_guard<std::mutex> g(ctx.benchLock);
        ctx.benchmarks = runBenchmarks(5);
        writeCsv(ctx.benchmarks, ctx.dataFile + ".benchmarks.csv");
        res.set_content(perf().dump(), "application/json");
    });

    get("/api/events", [&](const Req&) { json j = json::array(); for (auto& e : s.events) j.push_back({{"time", e.time}, {"kind", e.kind}, {"text", e.text}}); return j; });
    post("/api/reset", [&](const Req& q) {
        json b = body(q);
        if (b.value("confirm", std::string()) != "RESET") throw ServiceError(400, "Send confirm: RESET");
        s.reset(asInt(b, "junctions"), true);
        return json{{"reset", true}};
    });
}
