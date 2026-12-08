#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include "Airport.h"
#include "Flight.h"
#include "HashTable.h"
#include "LinkedList.h"
#include "Trie.h"

struct FlightNode {
    Flight* flight;
    FlightNode* next;
};

struct Vertex {
    Airport airport;
    FlightNode* flightsHead;

    Vertex() : flightsHead(nullptr) {}
};

struct Route {
    LinkedList<Flight*> flights;
    double totalPrice;
    int totalDuration;

    Route() : totalPrice(0), totalDuration(0) {}

    void clear() {
        flights.clear();
        totalPrice = 0;
        totalDuration = 0;
    }
};

// Adjacency-list graph: each airport has a linked list of outgoing flights.
// Hash tables give O(1) lookup by code/ID; the trie gives autocomplete.
class Graph {
private:
    Vertex* vertices;
    int airportCount;
    int capacity;
    int flightCount;

    HashTable<int> airportIndexTable;
    HashTable<Flight*> flightTable;
    Trie airportTrie;

    void growVertexArray();
    int getAirportIndex(const std::string& code) const;
    void deleteFlightsTo(int fromIndex, const std::string& destinationCode);
    void deleteFlightNode(FlightNode* node);
    bool runDijkstra(const std::string& sourceCode, const std::string& destinationCode,
                     bool usePrice, Route& route);
    void buildRoute(int sourceIndex, int destinationIndex, Flight** previousFlight, Route& route);

public:
    Graph();
    ~Graph();

    bool addAirport(const Airport& airport);
    bool removeAirport(const std::string& code);
    Airport* findAirport(const std::string& code);

    bool addFlight(const std::string& flightId, const std::string& sourceCode,
                   const std::string& destinationCode, double price, int duration, int seatCapacity);
    bool removeFlight(const std::string& flightId);
    Flight* findFlight(const std::string& flightId);

    bool flightHasPassengers(Flight* flight) const;
    bool airportHasPassengers(const std::string& code);

    int getAirportCount() const;
    int getFlightCount() const;
    Airport& getAirportAt(int index);
    FlightNode* getFlightsFromIndex(int index) const;
    int countFlightsFrom(const std::string& code) const;

    int getSuggestions(const std::string& prefix, std::string results[], int maxResults) const;

    bool findCheapestRoute(const std::string& sourceCode, const std::string& destinationCode, Route& route);
    bool findFastestRoute(const std::string& sourceCode, const std::string& destinationCode, Route& route);
    bool findFewestStopsRoute(const std::string& sourceCode, const std::string& destinationCode, Route& route);
};

#endif
