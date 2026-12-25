#pragma once
#include "algorithms/Graph.h"
#include "structures/AVLTree.h"
#include "structures/GeneralTree.h"
#include "structures/MaxHeap.h"
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

struct ServiceError : std::runtime_error {
    int code;   // HTTP status
    ServiceError(int c, const std::string& m) : std::runtime_error(m), code(c) {}
};

struct Event { long long time; std::string kind, text; };
struct RouteChange { int ambulance, incident; std::string outcome; double minutes; };
struct Candidate { int ambulance; double minutes; };

// All emergency rules live here. The REST layer only translates requests.
class EmergencySystem {
    int offsetMinutes = 0;                         // demo clock, to show aging without waiting
    Incident& need(int id);
    Ambulance& unit(int id);
    void requireJunction(int j) const;
    void enqueue(const Incident& i) { queue.push(i.id, i.severity, i.created, now()); }
    void release(Incident& i);
public:
    Graph graph;
    AVLTree incidents;
    MaxHeap queue;
    std::unique_ptr<Area> city;
    std::vector<Ambulance> ambulances;
    std::vector<Event> events;
    int nextIncident = 1;

    long long now() const;
    int clockOffset() const { return offsetMinutes; }
    void advanceClock(int minutes);
    void note(const std::string& kind, const std::string& text);
    void reset(int junctions, bool samples);
    void buildHierarchy();

    // incidents
    int report(const std::string& type, const std::string& desc, int severity, int junction, int id = 0);
    void updateIncident(int id, const std::string& type, const std::string& desc, int severity, int junction);
    void removeIncident(int id);
    void complete(int id);
    const Incident& incident(int id) { return need(id); }
    // ambulances and dispatch
    void addAmbulance(int id, int junction, const std::string& callsign);
    void updateAmbulance(int id, int junction, bool onDuty);
    void removeAmbulance(int id);
    std::vector<Candidate> candidates(int junction) const;   // available units, nearest first
    void assign(int ambulance, int incident);
    int dispatch(int incident);                             // returns ambulance ID
    int dispatchNext();                                     // returns incident ID
    // roads and hierarchy
    std::vector<RouteChange> updateRoad(int road, bool closed, int traffic, double baseMinutes);
    void addArea(const std::string& parent, const std::string& name);
    void moveJunction(int junction, const std::string& sector);
    std::vector<int> activePerJunction() const;
};
