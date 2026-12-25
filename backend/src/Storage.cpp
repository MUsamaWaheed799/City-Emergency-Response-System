#include "services/Storage.h"
#include "json.hpp"
#include <cstdio>
#include <fstream>
using json = nlohmann::json;

static json areaJson(const Area& a) {
    json j = {{"name", a.name}, {"kind", a.kind}, {"junction", a.junction}, {"children", json::array()}};
    for (auto& c : a.children) j["children"].push_back(areaJson(*c));
    return j;
}
static void readArea(const json& j, Area& a, int junctions) {
    for (auto& c : j.at("children")) {
        int n = c.at("junction").get<int>();
        if (n >= junctions) throw std::runtime_error("bad hierarchy junction");
        readArea(c, *a.add(c.at("name").get<std::string>(), c.at("kind").get<std::string>(), n), junctions);
    }
}

bool saveState(const EmergencySystem& s, const std::string& file) {
    json j = {{"version", 1}, {"nextIncident", s.nextIncident}};
    for (auto& n : s.graph.junctions) j["junctions"].push_back({n.lat, n.lng});
    for (auto& r : s.graph.roads) j["roads"].push_back({r.from, r.to, r.oneWay, r.km, r.baseMinutes, r.traffic, r.closed});
    j["incidents"] = json::array();
    for (auto* i : s.incidents.all())
        j["incidents"].push_back({{"id", i->id}, {"type", i->type}, {"desc", i->desc}, {"severity", i->severity}, {"junction", i->junction},
            {"created", i->created}, {"dispatched", i->dispatched}, {"completed", i->completed}, {"status", (int)i->status}, {"ambulance", i->ambulance}});
    j["ambulances"] = json::array();
    for (auto& a : s.ambulances) j["ambulances"].push_back({{"id", a.id}, {"location", a.location}, {"callsign", a.callsign}, {"incident", a.incident}, {"onDuty", a.onDuty}});
    j["events"] = json::array();
    for (auto& e : s.events) j["events"].push_back({e.time, e.kind, e.text});
    j["hierarchy"] = areaJson(*s.city);
    const std::string tmp = file + ".tmp";      // write fully, then replace
    { std::ofstream o(tmp); o << j.dump(-1, ' ', false, json::error_handler_t::replace); o.close(); if (!o) return false; }
    std::remove(file.c_str());
    return std::rename(tmp.c_str(), file.c_str()) == 0;
}

bool loadState(EmergencySystem& s, const std::string& file) {
    std::ifstream in(file);
    if (!in) in.open(file + ".tmp");
    if (!in) return false;
    json j = json::parse(in);
    auto check = [](bool ok) { if (!ok) throw std::runtime_error("invalid saved record"); };
    Graph g;
    for (auto& n : j.at("junctions")) g.addJunction(n.at(0), n.at(1));
    for (auto& r : j.at("roads")) check(g.addRoad(r.at(0), r.at(1), r.at(2), r.at(3), r.at(4), r.at(5), r.at(6)) >= 0);
    s.graph = std::move(g);
    s.incidents.clear(); s.queue.clear(); s.ambulances.clear(); s.events.clear();
    s.nextIncident = j.at("nextIncident");
    for (auto& a : j.at("ambulances")) {
        Ambulance u; u.id = a.at("id"); u.location = a.at("location"); u.callsign = a.at("callsign"); u.incident = a.at("incident"); u.onDuty = a.at("onDuty");
        check(s.graph.valid(u.location)); s.ambulances.push_back(u);
    }
    for (auto& v : j.at("incidents")) {
        Incident i; i.id = v.at("id"); i.type = v.at("type"); i.desc = v.at("desc"); i.severity = v.at("severity"); i.junction = v.at("junction");
        i.created = v.at("created"); i.dispatched = v.at("dispatched"); i.completed = v.at("completed");
        int st = v.at("status"); i.status = (Status)st; i.ambulance = v.at("ambulance");
        check(st >= 0 && st <= 2 && s.graph.valid(i.junction) && i.severity >= 1 && i.severity <= 5 && s.incidents.insert(i));
        if (i.status == Status::Pending) s.queue.push(i.id, i.severity, i.created, s.now());
    }
    for (auto& a : s.ambulances) if (a.incident >= 0) {   // restore active routes
        Incident* i = s.incidents.find(a.incident);
        check(i && i->status == Status::Dispatched && i->ambulance == a.id);
        a.route = s.graph.astar(a.location, i->junction);
    }
    for (auto& e : j.at("events")) s.events.push_back({e.at(0), e.at(1), e.at(2)});
    const json& h = j.at("hierarchy");
    s.city = std::make_unique<Area>("City", "city");
    readArea(h, *s.city, s.graph.size());
    return true;
}
