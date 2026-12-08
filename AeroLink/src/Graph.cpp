#include "Graph.h"
#include "MinHeap.h"
#include "Queue.h"
#include "Utils.h"

using namespace std;

const double INFINITE_DISTANCE = 1e18;

Graph::Graph() : airportIndexTable(101), flightTable(101) {
    capacity = 10;
    airportCount = 0;
    flightCount = 0;
    vertices = new Vertex[capacity];
}

Graph::~Graph() {
    for (int i = 0; i < airportCount; i++) {
        FlightNode* node = vertices[i].flightsHead;
        while (node != nullptr) {
            FlightNode* nextNode = node->next;
            delete node->flight;
            delete node;
            node = nextNode;
        }
    }
    delete[] vertices;
}

void Graph::growVertexArray() {
    int newCapacity = capacity * 2;
    Vertex* newVertices = new Vertex[newCapacity];
    for (int i = 0; i < airportCount; i++) {
        newVertices[i] = vertices[i];
    }
    delete[] vertices;
    vertices = newVertices;
    capacity = newCapacity;
}

int Graph::getAirportIndex(const string& code) const {
    int index;
    if (airportIndexTable.search(code, index)) {
        return index;
    }
    return -1;
}

bool Graph::addAirport(const Airport& airport) {
    if (airportIndexTable.contains(airport.code)) {
        return false;
    }
    if (airportCount == capacity) {
        growVertexArray();
    }

    vertices[airportCount].airport = airport;
    vertices[airportCount].flightsHead = nullptr;
    airportIndexTable.insert(airport.code, airportCount);
    airportCount++;

    airportTrie.insert(airport.code, airport.code);
    airportTrie.insert(airport.name, airport.code);
    airportTrie.insert(airport.city, airport.code);
    return true;
}

// Also removes flights to and from it; the last airport fills the gap in the array.
bool Graph::removeAirport(const string& code) {
    int index = getAirportIndex(code);
    if (index == -1 || airportHasPassengers(code)) {
        return false;
    }

    FlightNode* node = vertices[index].flightsHead;
    while (node != nullptr) {
        FlightNode* nextNode = node->next;
        deleteFlightNode(node);
        node = nextNode;
    }
    vertices[index].flightsHead = nullptr;

    for (int i = 0; i < airportCount; i++) {
        if (i != index) {
            deleteFlightsTo(i, code);
        }
    }

    Airport removed = vertices[index].airport;
    airportTrie.remove(removed.code, removed.code);
    airportTrie.remove(removed.name, removed.code);
    airportTrie.remove(removed.city, removed.code);
    airportIndexTable.remove(code);

    int lastIndex = airportCount - 1;
    if (index != lastIndex) {
        vertices[index] = vertices[lastIndex];
        string movedCode = vertices[index].airport.code;
        airportIndexTable.remove(movedCode);
        airportIndexTable.insert(movedCode, index);
    }
    vertices[lastIndex].flightsHead = nullptr;
    airportCount--;
    return true;
}

void Graph::deleteFlightsTo(int fromIndex, const string& destinationCode) {
    FlightNode* previous = nullptr;
    FlightNode* current = vertices[fromIndex].flightsHead;

    while (current != nullptr) {
        if (current->flight->destinationCode == destinationCode) {
            FlightNode* toDelete = current;
            if (previous == nullptr) {
                vertices[fromIndex].flightsHead = current->next;
            } else {
                previous->next = current->next;
            }
            current = current->next;
            deleteFlightNode(toDelete);
        } else {
            previous = current;
            current = current->next;
        }
    }
}

Airport* Graph::findAirport(const string& code) {
    int index = getAirportIndex(code);
    if (index == -1) {
        return nullptr;
    }
    return &vertices[index].airport;
}

bool Graph::addFlight(const string& flightId, const string& sourceCode, const string& destinationCode,
                      double price, int duration, int seatCapacity) {
    if (flightTable.contains(flightId)) {
        return false;
    }
    int sourceIndex = getAirportIndex(sourceCode);
    int destinationIndex = getAirportIndex(destinationCode);
    if (sourceIndex == -1 || destinationIndex == -1 || sourceIndex == destinationIndex) {
        return false;
    }
    if (price <= 0 || duration <= 0 || seatCapacity <= 0) {
        return false;
    }

    Flight* flight = new Flight(flightId, sourceCode, destinationCode, price, duration, seatCapacity);
    FlightNode* newNode = new FlightNode;
    newNode->flight = flight;
    newNode->next = nullptr;

    if (vertices[sourceIndex].flightsHead == nullptr) {
        vertices[sourceIndex].flightsHead = newNode;
    } else {
        FlightNode* current = vertices[sourceIndex].flightsHead;
        while (current->next != nullptr) {
            current = current->next;
        }
        current->next = newNode;
    }

    flightTable.insert(flightId, flight);
    flightCount++;
    return true;
}

bool Graph::removeFlight(const string& flightId) {
    Flight* flight = findFlight(flightId);
    if (flight == nullptr || flightHasPassengers(flight)) {
        return false;
    }

    int sourceIndex = getAirportIndex(flight->sourceCode);
    FlightNode* previous = nullptr;
    FlightNode* current = vertices[sourceIndex].flightsHead;
    while (current != nullptr && current->flight != flight) {
        previous = current;
        current = current->next;
    }
    if (current == nullptr) {
        return false;
    }

    if (previous == nullptr) {
        vertices[sourceIndex].flightsHead = current->next;
    } else {
        previous->next = current->next;
    }
    deleteFlightNode(current);
    return true;
}

// The caller must unlink the node from its list first.
void Graph::deleteFlightNode(FlightNode* node) {
    flightTable.remove(node->flight->flightId);
    delete node->flight;
    delete node;
    flightCount--;
}

Flight* Graph::findFlight(const string& flightId) {
    Flight* flight;
    if (flightTable.search(flightId, flight)) {
        return flight;
    }
    return nullptr;
}

bool Graph::flightHasPassengers(Flight* flight) const {
    return flight->availableSeats < flight->capacity || !flight->waitlist.isEmpty();
}

bool Graph::airportHasPassengers(const string& code) {
    for (int i = 0; i < airportCount; i++) {
        FlightNode* node = vertices[i].flightsHead;
        while (node != nullptr) {
            Flight* flight = node->flight;
            bool touchesAirport = (flight->sourceCode == code || flight->destinationCode == code);
            if (touchesAirport && flightHasPassengers(flight)) {
                return true;
            }
            node = node->next;
        }
    }
    return false;
}

int Graph::getAirportCount() const {
    return airportCount;
}

int Graph::getFlightCount() const {
    return flightCount;
}

Airport& Graph::getAirportAt(int index) {
    return vertices[index].airport;
}

FlightNode* Graph::getFlightsFromIndex(int index) const {
    return vertices[index].flightsHead;
}

int Graph::countFlightsFrom(const string& code) const {
    int index = getAirportIndex(code);
    if (index == -1) {
        return 0;
    }
    int count = 0;
    for (FlightNode* node = vertices[index].flightsHead; node != nullptr; node = node->next) {
        count++;
    }
    return count;
}

int Graph::getSuggestions(const string& prefix, string results[], int maxResults) const {
    return airportTrie.getSuggestions(prefix, results, maxResults);
}

bool Graph::findCheapestRoute(const string& sourceCode, const string& destinationCode, Route& route) {
    return runDijkstra(sourceCode, destinationCode, true, route);
}

bool Graph::findFastestRoute(const string& sourceCode, const string& destinationCode, Route& route) {
    return runDijkstra(sourceCode, destinationCode, false, route);
}

// Dijkstra with a min-heap; the weight is price (usePrice) or duration.
// Lazy deletion: push a new entry when a distance improves and skip stale ones.
bool Graph::runDijkstra(const string& sourceCode, const string& destinationCode,
                        bool usePrice, Route& route) {
    route.clear();
    int sourceIndex = getAirportIndex(sourceCode);
    int destinationIndex = getAirportIndex(destinationCode);
    if (sourceIndex == -1 || destinationIndex == -1 || sourceIndex == destinationIndex) {
        return false;
    }

    double* distance = new double[airportCount];
    bool* finalized = new bool[airportCount];
    Flight** previousFlight = new Flight*[airportCount];
    for (int i = 0; i < airportCount; i++) {
        distance[i] = INFINITE_DISTANCE;
        finalized[i] = false;
        previousFlight[i] = nullptr;
    }

    MinHeap heap;
    distance[sourceIndex] = 0;
    heap.insert(0, sourceIndex);

    while (!heap.isEmpty()) {
        HeapNode current = heap.extractMin();
        int currentIndex = current.airportIndex;
        if (finalized[currentIndex]) {
            continue;
        }
        finalized[currentIndex] = true;
        if (currentIndex == destinationIndex) {
            break;
        }

        for (FlightNode* node = vertices[currentIndex].flightsHead; node != nullptr; node = node->next) {
            int nextIndex = getAirportIndex(node->flight->destinationCode);
            double weight;
            if (usePrice) {
                weight = node->flight->price;
            } else {
                weight = node->flight->duration;
            }

            double newDistance = distance[currentIndex] + weight;
            if (!finalized[nextIndex] && newDistance < distance[nextIndex]) {
                distance[nextIndex] = newDistance;
                previousFlight[nextIndex] = node->flight;
                heap.insert(newDistance, nextIndex);
            }
        }
    }

    bool found = finalized[destinationIndex];
    if (found) {
        buildRoute(sourceIndex, destinationIndex, previousFlight, route);
    }

    delete[] distance;
    delete[] finalized;
    delete[] previousFlight;
    return found;
}

// BFS goes outward one flight at a time, so the first path found has the fewest flights.
bool Graph::findFewestStopsRoute(const string& sourceCode, const string& destinationCode, Route& route) {
    route.clear();
    int sourceIndex = getAirportIndex(sourceCode);
    int destinationIndex = getAirportIndex(destinationCode);
    if (sourceIndex == -1 || destinationIndex == -1 || sourceIndex == destinationIndex) {
        return false;
    }

    bool* visited = new bool[airportCount];
    Flight** previousFlight = new Flight*[airportCount];
    for (int i = 0; i < airportCount; i++) {
        visited[i] = false;
        previousFlight[i] = nullptr;
    }

    Queue<int> queue;
    visited[sourceIndex] = true;
    queue.enqueue(sourceIndex);
    bool found = false;

    while (!queue.isEmpty() && !found) {
        int currentIndex = queue.dequeue();
        for (FlightNode* node = vertices[currentIndex].flightsHead; node != nullptr; node = node->next) {
            int nextIndex = getAirportIndex(node->flight->destinationCode);
            if (!visited[nextIndex]) {
                visited[nextIndex] = true;
                previousFlight[nextIndex] = node->flight;
                queue.enqueue(nextIndex);
                if (nextIndex == destinationIndex) {
                    found = true;
                    break;
                }
            }
        }
    }

    if (found) {
        buildRoute(sourceIndex, destinationIndex, previousFlight, route);
    }

    delete[] visited;
    delete[] previousFlight;
    return found;
}

// Walks previousFlight back from the destination, inserting at the front to get travel order.
void Graph::buildRoute(int sourceIndex, int destinationIndex, Flight** previousFlight, Route& route) {
    int currentIndex = destinationIndex;
    while (currentIndex != sourceIndex) {
        Flight* flight = previousFlight[currentIndex];
        route.flights.insertAtFront(flight);
        route.totalPrice += flight->price;
        route.totalDuration += flight->duration;
        currentIndex = getAirportIndex(flight->sourceCode);
    }
}
