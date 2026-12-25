#include "api/Api.h"
#include "services/Storage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    std::string data = "data/state.json", web = "frontend/dist";
    int port = 8080;
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i];
        if (k == "--port") port = std::atoi(argv[i + 1]);
        else if (k == "--data") data = argv[i + 1];
        else if (k == "--web") web = argv[i + 1];
    }
    EmergencySystem system;
    try {
        if (!loadState(system, data)) { system.reset(100, true); if (!saveState(system, data)) { std::cerr << "Cannot write " << data << " (run from the project folder)\n"; return 1; } }
    } catch (const std::exception& e) {       // keep the damaged file for inspection
        std::cerr << "Saved data is corrupt (" << e.what() << "). Copied to " << data << ".corrupt; loading sample data.\n";
        { std::ifstream in(data, std::ios::binary); std::ofstream(data + ".corrupt", std::ios::binary) << in.rdbuf(); }
        system.reset(100, true);
        if (!saveState(system, data)) return 1;
    }
    httplib::Server server;
    server.set_payload_max_length(64 * 1024);
    ApiContext ctx{system, data, {}, {}, {}};
    registerRoutes(server, ctx);
    if (server.set_mount_point("/", web)) std::cout << "Serving the web app from " << web << "\n";
    if (!server.bind_to_port("127.0.0.1", port)) { std::cerr << "Port " << port << " is already in use\n"; return 1; }
    std::cout << "CERS backend listening on http://127.0.0.1:" << port << std::endl;
    server.listen_after_bind();
}
