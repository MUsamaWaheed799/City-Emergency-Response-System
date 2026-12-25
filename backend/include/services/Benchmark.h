#pragma once
#include <string>
#include <vector>

struct Measurement { int junctions, roads; std::string operation; int runs; double meanMs, minMs, maxMs; };
std::vector<Measurement> runBenchmarks(int runs);
bool writeCsv(const std::vector<Measurement>& m, const std::string& file);
