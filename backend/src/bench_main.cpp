#include "services/Benchmark.h"
#include <cstdio>
#include <cstdlib>
#include <string>
int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "benchmark_results.csv";
    int runs = argc > 2 ? std::atoi(argv[2]) : 10;
    if (runs < 1) runs = 10;
    auto m = runBenchmarks(runs);
    for (auto& r : m) std::printf("%6d  %-28s mean %10.4f ms  (min %.4f, max %.4f)\n", r.junctions, r.operation.c_str(), r.meanMs, r.minMs, r.maxMs);
    if (!writeCsv(m, out)) { std::fprintf(stderr, "Could not write %s\n", out.c_str()); return 1; }
    std::printf("Saved %s\n", out.c_str());
}
