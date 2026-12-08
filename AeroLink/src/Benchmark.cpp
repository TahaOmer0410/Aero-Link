#include "Benchmark.h"
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include "Graph.h"
#include "HashTable.h"
#include "Utils.h"

using namespace std;

const int ROUTE_QUERIES = 200;
const int LOOKUPS = 1000000;
const int FLIGHTS_PER_AIRPORT = 5;

// Turns 0, 1, 2 ... into AAA, AAB, AAC ... (enough for 17,576 airports).
static string makeAirportCode(int number) {
    string code = "AAA";
    code[2] = 'A' + number % 26;
    number = number / 26;
    code[1] = 'A' + number % 26;
    number = number / 26;
    code[0] = 'A' + number % 26;
    return code;
}

static double elapsedMilliseconds(clock_t start, clock_t end) {
    return 1000.0 * (end - start) / CLOCKS_PER_SEC;
}

// A ring of flights keeps every airport reachable; random flights are added on top.
static void buildRandomNetwork(Graph& graph, int airportCount) {
    for (int i = 0; i < airportCount; i++) {
        Airport airport;
        airport.code = makeAirportCode(i);
        airport.name = "Airport " + intToString(i);
        airport.city = "City " + intToString(i);
        airport.country = "Testland";
        graph.addAirport(airport);
    }

    int flightNumber = 1;
    for (int i = 0; i < airportCount; i++) {
        string source = makeAirportCode(i);
        graph.addFlight("F" + intToString(flightNumber), source, makeAirportCode((i + 1) % airportCount),
                        50 + rand() % 950, 30 + rand() % 870, 100);
        flightNumber++;

        for (int j = 1; j < FLIGHTS_PER_AIRPORT; j++) {
            int destination = rand() % airportCount;
            if (destination == i) {
                continue;
            }
            graph.addFlight("F" + intToString(flightNumber), source, makeAirportCode(destination),
                            50 + rand() % 950, 30 + rand() % 870, 100);
            flightNumber++;
        }
    }
}

// type 1 = cheapest (Dijkstra), 2 = fewest stops (BFS). Returns average ms per query.
static double timeRouteQueries(Graph& graph, int airportCount, int type) {
    string sources[ROUTE_QUERIES];
    string destinations[ROUTE_QUERIES];
    for (int i = 0; i < ROUTE_QUERIES; i++) {
        int from = rand() % airportCount;
        int to = (from + 1 + rand() % (airportCount - 1)) % airportCount;
        sources[i] = makeAirportCode(from);
        destinations[i] = makeAirportCode(to);
    }

    Route route;
    clock_t start = clock();
    for (int i = 0; i < ROUTE_QUERIES; i++) {
        if (type == 1) {
            graph.findCheapestRoute(sources[i], destinations[i], route);
        } else {
            graph.findFewestStopsRoute(sources[i], destinations[i], route);
        }
    }
    clock_t end = clock();
    return elapsedMilliseconds(start, end) / ROUTE_QUERIES;
}

static double timeAirportLookups(Graph& graph, int airportCount) {
    string* codes = new string[airportCount];
    for (int i = 0; i < airportCount; i++) {
        codes[i] = makeAirportCode(i);
    }
    int* picks = new int[LOOKUPS];
    for (int i = 0; i < LOOKUPS; i++) {
        picks[i] = rand() % airportCount;
    }

    int found = 0;
    clock_t start = clock();
    for (int i = 0; i < LOOKUPS; i++) {
        if (graph.findAirport(codes[picks[i]]) != nullptr) {
            found++;
        }
    }
    clock_t end = clock();

    delete[] codes;
    delete[] picks;
    if (found != LOOKUPS) {
        printWarning("Some airport lookups failed during the benchmark.");
    }
    return elapsedMilliseconds(start, end);
}

static double timeBookingLookups(int bookingCount) {
    HashTable<int> bookingTable;
    string* bookingIds = new string[bookingCount];
    for (int i = 0; i < bookingCount; i++) {
        bookingIds[i] = "BK" + intToString(100000 + i);
        bookingTable.insert(bookingIds[i], i);
    }
    int* picks = new int[LOOKUPS];
    for (int i = 0; i < LOOKUPS; i++) {
        picks[i] = rand() % bookingCount;
    }

    int found = 0;
    int value;
    clock_t start = clock();
    for (int i = 0; i < LOOKUPS; i++) {
        if (bookingTable.search(bookingIds[picks[i]], value)) {
            found++;
        }
    }
    clock_t end = clock();

    delete[] bookingIds;
    delete[] picks;
    if (found != LOOKUPS) {
        printWarning("Some booking lookups failed during the benchmark.");
    }
    return elapsedMilliseconds(start, end);
}

string runBenchmark() {
    printInfo("Building random networks. This may take a few seconds...");
    srand((unsigned)time(nullptr));

    const int SIZE_COUNT = 4;
    int sizes[SIZE_COUNT] = {100, 1000, 5000, 10000};

    stringstream report;
    report << "Benchmark\n";
    report << "==================================================\n\n";
    report << left << setw(10) << "Airports" << setw(10) << "Flights"
           << setw(15) << "Dijkstra(ms)" << setw(12) << "BFS(ms)"
           << setw(18) << "Airport lookup" << "Booking lookup\n";
    report << setw(10) << "" << setw(10) << "" << setw(15) << "avg/query" << setw(12) << "avg/query"
           << setw(18) << "1M total(ms)" << "1M total(ms)\n";
    report << "-------------------------------------------------------------------------------\n";

    for (int i = 0; i < SIZE_COUNT; i++) {
        int airportCount = sizes[i];
        Graph graph;
        buildRandomNetwork(graph, airportCount);

        double dijkstraTime = timeRouteQueries(graph, airportCount, 1);
        double bfsTime = timeRouteQueries(graph, airportCount, 2);
        double airportLookupTime = timeAirportLookups(graph, airportCount);
        double bookingLookupTime = timeBookingLookups(airportCount * 2);

        report << fixed << setprecision(3)
               << setw(10) << airportCount << setw(10) << graph.getFlightCount()
               << setw(15) << dijkstraTime << setw(12) << bfsTime
               << setw(18) << airportLookupTime << bookingLookupTime << "\n";
    }

    report << "\nExpected growth:\n";
    report << "  Dijkstra with min-heap : O((V + E) log V)\n";
    report << "  BFS                    : O(V + E)\n";
    report << "  Hash table lookups     : O(1) on average, so the 1M-lookup time stays almost flat.\n";
    report << "  (Booking lookup uses 2 x airports booking IDs. clock() has about 1 ms resolution.)\n";
    return report.str();
}
