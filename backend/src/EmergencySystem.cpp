#include "services/EmergencySystem.h"
#include "structures/MergeSort.h"
#include <cmath>
#include <ctime>
#include <limits>

long long EmergencySystem::now() const { return (long long)std::time(nullptr) + offsetMinutes * 60LL; }

void EmergencySystem::advanceClock(int minutes) {
    if (minutes < 1 || minutes > 1440 || offsetMinutes + (long long)minutes > 525600) throw ServiceError(400, "Minutes must be 1 to 1440");
    offsetMinutes += minutes; queue.age(now());
}

void EmergencySystem::note(const std::string& kind, const std::string& text) {
    events.push_back({now(), kind, text});
    if (events.size() > 200) events.erase(events.begin());
}

void EmergencySystem::requireJunction(int j) const {
    if (!graph.valid(j)) throw ServiceError(400, "Junction must be 0 to " + std::to_string(graph.size() - 1));
}
Incident& EmergencySystem::need(int id) {
    Incident* i = incidents.find(id);
    if (!i) throw ServiceError(404, "Incident " + std::to_string(id) + " not found");
    return *i;
}
Ambulance& EmergencySystem::unit(int id) {
    for (auto& a : ambulances) if (a.id == id) return a;
    throw ServiceError(404, "Ambulance " + std::to_string(id) + " not found");
}

void EmergencySystem::buildHierarchy() {
    city = std::make_unique<Area>("City", "city");
    int cols = (int)std::ceil(std::sqrt((double)graph.size())), rows = (graph.size() + cols - 1) / cols;
    const char* zones[] = {"South-West", "South-East", "North-West", "North-East"};
    std::vector<Area*> sectors;
    for (int z = 0; z < 4; ++z) {
        Area* zone = city->add(zones[z], "zone");
        for (int s = 0; s < 4; ++s) sectors.push_back(zone->add(std::string(zones[z]) + " " + std::to_string(s + 1), "sector"));
    }
    for (int i = 0; i < graph.size(); ++i) {
        int r = i / cols * 4 / rows, c = i % cols * 4 / cols;          // 4 x 4 blocks
        int zone = (r / 2) * 2 + c / 2, sector = (r % 2) * 2 + c % 2;
        sectors[zone * 4 + sector]->add("Junction " + std::to_string(i), "junction", i);
    }
}

void EmergencySystem::reset(int junctions, bool samples) {
    if (junctions < 100 || junctions > 10000) throw ServiceError(400, "Junctions must be 100 to 10000");
    graph = Graph::city(junctions);
    incidents.clear(); queue.clear(); ambulances.clear(); events.clear();
    nextIncident = 1; offsetMinutes = 0;
    buildHierarchy();
    int n = graph.size(), id = 1;
    for (int at : {0, 9, n / 2 + 4, n - 10, n - 1}) { addAmbulance(id, at, "Medic " + std::to_string(id)); ++id; }
    if (samples) {
        report("Road accident", "Two vehicles, one person trapped", 4, 27);
        report("Medical", "Chest pain, adult", 5, 63);
        report("Fire", "Kitchen fire, smoke reported", 3, 81);
        report("Medical", "Minor fall", 1, 14);
    }
    note("System", "Sample city loaded with " + std::to_string(n) + " junctions and " + std::to_string(graph.roads.size()) + " roads");
}

int EmergencySystem::report(const std::string& type, const std::string& desc, int severity, int junction, int id) {
    if (type.empty() || type.size() > 40) throw ServiceError(400, "Type is required (40 characters at most)");
    if (desc.size() > 300) throw ServiceError(400, "Description is limited to 300 characters");
    if (severity < 1 || severity > 5) throw ServiceError(400, "Severity must be 1 to 5");
    requireJunction(junction);
    if (id < 0 || id > 1000000000) throw ServiceError(400, "Incident ID must be 1 to 1000000000");
    if (id == 0) { while (incidents.find(nextIncident)) ++nextIncident; id = nextIncident; }
    Incident i; i.id = id; i.type = type; i.desc = desc; i.severity = severity; i.junction = junction; i.created = now();
    if (!incidents.insert(i)) throw ServiceError(409, "Incident " + std::to_string(id) + " already exists");
    enqueue(i);
    note("Incident", "Incident " + std::to_string(id) + " reported: " + type + ", severity " + std::to_string(severity));
    return id;
}

void EmergencySystem::updateIncident(int id, const std::string& type, const std::string& desc, int severity, int junction) {
    Incident& i = need(id);
    if (i.status == Status::Completed) throw ServiceError(409, "A completed incident cannot be changed");
    if (type.empty() || type.size() > 40 || desc.size() > 300 || severity < 1 || severity > 5) throw ServiceError(400, "Check type, description and severity (1 to 5)");
    requireJunction(junction);
    if (i.status == Status::Dispatched && junction != i.junction) throw ServiceError(409, "Junction cannot change after dispatch");
    i.type = type; i.desc = desc; i.severity = severity; i.junction = junction;
    if (queue.remove(id)) enqueue(i);                     // update priority
    note("Incident", "Incident " + std::to_string(id) + " updated");
}

void EmergencySystem::removeIncident(int id) {
    Incident& i = need(id);
    if (i.status == Status::Dispatched) { Ambulance& a = unit(i.ambulance); a.incident = -1; a.route = Route{}; }
    queue.remove(id); incidents.erase(id);
    note("Incident", "Incident " + std::to_string(id) + " deleted");
}

void EmergencySystem::complete(int id) {
    Incident& i = need(id);
    if (i.status != Status::Dispatched) throw ServiceError(409, "Only a dispatched incident can be completed");
    Ambulance& a = unit(i.ambulance);
    a.location = i.junction; a.incident = -1; a.route = Route{};
    i.status = Status::Completed; i.completed = now();
    note("Dispatch", "Incident " + std::to_string(id) + " completed by ambulance " + std::to_string(a.id));
}

void EmergencySystem::addAmbulance(int id, int junction, const std::string& callsign) {
    if (id < 1) throw ServiceError(400, "Ambulance ID must be positive");
    if (callsign.empty() || callsign.size() > 40) throw ServiceError(400, "Call sign is required (40 characters at most)");
    requireJunction(junction);
    for (auto& a : ambulances) if (a.id == id) throw ServiceError(409, "Ambulance ID already exists");
    Ambulance a; a.id = id; a.location = junction; a.callsign = callsign; ambulances.push_back(a);
}
void EmergencySystem::updateAmbulance(int id, int junction, bool onDuty) {
    Ambulance& a = unit(id);
    requireJunction(junction);
    if (a.incident >= 0) throw ServiceError(409, "Ambulance is on a call. Complete the incident first");
    a.location = junction; a.onDuty = onDuty;
}
void EmergencySystem::removeAmbulance(int id) {
    if (unit(id).incident >= 0) throw ServiceError(409, "Ambulance is on a call");
    for (size_t k = 0; k < ambulances.size(); ++k) if (ambulances[k].id == id) { ambulances.erase(ambulances.begin() + k); return; }
}

std::vector<Candidate> EmergencySystem::candidates(int junction) const {
    requireJunction(junction);
    auto t = graph.timesTo(junction);
    std::vector<Candidate> v;
    for (auto& a : ambulances) if (a.available() && std::isfinite(t[a.location])) v.push_back({a.id, t[a.location]});
    mergeSort(v, [](const Candidate& x, const Candidate& y) { return x.minutes < y.minutes; });
    return v;
}

void EmergencySystem::assign(int ambulance, int incidentId) {
    Ambulance& a = unit(ambulance);
    Incident& i = need(incidentId);
    if (!a.available()) throw ServiceError(409, "Ambulance is not available");
    if (i.status != Status::Pending) throw ServiceError(409, "Incident is not pending");
    Route r = graph.astar(a.location, i.junction);
    if (!r.found) throw ServiceError(409, "No open route from this ambulance to junction " + std::to_string(i.junction));
    a.incident = incidentId; a.route = r;
    i.ambulance = ambulance; i.status = Status::Dispatched; i.dispatched = now();
    queue.remove(incidentId);
    note("Dispatch", "Ambulance " + std::to_string(ambulance) + " sent to incident " + std::to_string(incidentId));
}

int EmergencySystem::dispatch(int incidentId) {
    Incident& i = need(incidentId);
    if (i.status != Status::Pending) throw ServiceError(409, "Incident is not pending");
    auto c = candidates(i.junction);
    if (c.empty()) throw ServiceError(409, "No available ambulance can reach incident " + std::to_string(incidentId));
    assign(c[0].ambulance, incidentId);
    return c[0].ambulance;
}

int EmergencySystem::dispatchNext() {
    queue.age(now());
    std::vector<int> skipped;       // extracted but currently unreachable
    Entry e; int chosen = -1;
    bool anyUnit = false;
    for (auto& a : ambulances) anyUnit |= a.available();
    while (anyUnit && queue.pop(e)) {
        Incident& i = need(e.id);
        auto c = candidates(i.junction);
        if (c.empty()) { skipped.push_back(e.id); continue; }
        enqueue(i);                  // assign() removes it from the queue
        assign(c[0].ambulance, e.id); chosen = e.id; break;
    }
    for (int id : skipped) enqueue(need(id));
    if (chosen < 0) throw ServiceError(409, queue.items().empty() ? "No pending incidents"
                                            : "No available ambulance can reach a pending incident");
    return chosen;
}

void EmergencySystem::release(Incident& i) {
    Ambulance& a = unit(i.ambulance);
    a.incident = -1; a.route = Route{};
    i.ambulance = -1; i.status = Status::Pending; i.dispatched = 0;
    enqueue(i);                     // keeps its original arrival time, so it keeps its aging
}

std::vector<RouteChange> EmergencySystem::updateRoad(int road, bool closed, int traffic, double baseMinutes) {
    if (road < 0 || road >= (int)graph.roads.size()) throw ServiceError(404, "Road not found");
    if (!graph.updateRoad(road, closed, traffic, baseMinutes)) throw ServiceError(400, "Traffic must be 0 to 2 and base time above 0 (10000 at most)");
    note("Road", "Road " + std::to_string(road) + (closed ? " closed" : " open") + ", traffic level " + std::to_string(traffic));
    std::vector<RouteChange> changes;
    std::vector<int> stranded;
    for (auto& a : ambulances) {           // recalculate every active route
        if (a.incident < 0) continue;
        Incident& i = need(a.incident);
        Route r = graph.astar(a.location, i.junction);
        if (!r.found) { stranded.push_back(i.id); continue; }
        if (r.path != a.route.path || std::fabs(r.minutes - a.route.minutes) > 1e-9)
            changes.push_back({a.id, i.id, r.path != a.route.path ? "rerouted" : "time updated", r.minutes});
        a.route = r;
    }
    for (int id : stranded) {
        Incident& i = need(id);
        int old = i.ambulance;
        release(i);
        std::string outcome = "destination unreachable, incident returned to queue";
        double minutes = 0;
        auto c = candidates(i.junction);
        if (!c.empty()) { assign(c[0].ambulance, id); outcome = "reassigned to ambulance " + std::to_string(c[0].ambulance); minutes = c[0].minutes; }
        changes.push_back({old, id, outcome, minutes});
    }
    return changes;
}

void EmergencySystem::addArea(const std::string& parent, const std::string& name) {
    Area* p = city->find(parent);
    if (!p) throw ServiceError(404, "Parent area not found");
    if (p->kind != "city" && p->kind != "zone") throw ServiceError(400, "Zones go under the city, sectors under a zone");
    if (name.empty() || name.size() > 40) throw ServiceError(400, "Name is required (40 characters at most)");
    if (name.rfind("Junction ", 0) == 0 || city->find(name)) throw ServiceError(409, "That name is already used or reserved");
    p->add(name, p->kind == "city" ? "zone" : "sector");
}
void EmergencySystem::moveJunction(int junction, const std::string& sector) {
    requireJunction(junction);
    Area* s = city->find(sector);
    if (!s || s->kind != "sector") throw ServiceError(404, "Sector not found");
    if (auto node = city->detachJunction(junction)) s->children.push_back(std::move(node));
}
std::vector<int> EmergencySystem::activePerJunction() const {
    std::vector<int> v(graph.size(), 0);
    for (auto* i : incidents.all()) if (i->status != Status::Completed) ++v[i->junction];
    return v;
}
