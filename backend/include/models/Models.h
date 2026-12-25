#pragma once
#include <string>
#include <vector>

enum class Status { Pending, Dispatched, Completed };

struct Incident {
    int id = 0;
    std::string type, desc;
    int severity = 1, junction = 0;                        // severity 1 (minor) .. 5 (critical)
    long long created = 0, dispatched = 0, completed = 0;  // epoch seconds
    Status status = Status::Pending;
    int ambulance = -1;
};

struct Junction { int id; double lat, lng; };

// One physical road. A two-way road is stored once and used in both directions.
struct Road {
    int id, from, to;
    bool oneWay;
    double km, baseMinutes;
    int traffic = 0;       // 0 light, 1 moderate, 2 heavy
    bool closed = false;
    double minutes() const { static const double f[] = {1.0, 1.5, 2.5}; return baseMinutes * f[traffic]; }
};

struct Route {
    bool found = false;
    double minutes = 0, km = 0;
    std::vector<int> path;  // junction IDs
    int explored = 0;
};

struct Ambulance {
    int id = 0, location = 0;
    std::string callsign;
    int incident = -1;
    bool onDuty = true;
    Route route;            // active route to the assigned incident
    bool available() const { return onDuty && incident < 0; }
};
