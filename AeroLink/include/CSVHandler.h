#ifndef CSVHANDLER_H
#define CSVHANDLER_H

#include <string>
#include "Graph.h"

// airports.csv: Code,Name,City,Country
// flights.csv:  FlightID,Source,Destination,Price,DurationMinutes,Capacity
bool loadAirports(const std::string& filename, Graph& graph);
bool loadFlights(const std::string& filename, Graph& graph);
bool saveAirports(const std::string& filename, Graph& graph);
bool saveFlights(const std::string& filename, Graph& graph);

#endif
