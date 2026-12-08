#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <string>

// Times Dijkstra, BFS and hash-table lookups on random networks of growing size
// and returns the results as a text table.
std::string runBenchmark();

#endif
