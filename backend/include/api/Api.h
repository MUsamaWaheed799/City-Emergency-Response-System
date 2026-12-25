#pragma once
#include "services/Benchmark.h"
#include "services/EmergencySystem.h"
#include "httplib.h"
#include <mutex>
#include <string>

struct ApiContext {
    EmergencySystem& system;
    std::string dataFile;
    std::mutex lock;                       // simultaneous calls are processed one at a time
    std::mutex benchLock;
    std::vector<Measurement> benchmarks;
};
void registerRoutes(httplib::Server& server, ApiContext& ctx);
