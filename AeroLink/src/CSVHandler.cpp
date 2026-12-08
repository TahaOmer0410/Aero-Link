#include "CSVHandler.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include "Utils.h"

using namespace std;

// Returns the real field count (may exceed maxFields) so bad rows can be rejected.
static int splitLine(const string& line, string fields[], int maxFields) {
    stringstream stream(line);
    string part;
    int count = 0;
    while (getline(stream, part, ',')) {
        if (count < maxFields) {
            fields[count] = trim(part);
        }
        count++;
    }
    return count;
}

// Files saved by Notepad may start with an invisible UTF-8 marker (BOM).
static void removeByteOrderMark(string& line) {
    if (line.length() >= 3 && (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
        line = line.substr(3);
    }
}

static void warnLine(const string& filename, int lineNumber, const string& reason) {
    printWarning(filename + " line " + intToString(lineNumber) + ": " + reason + " - record skipped.");
}

bool loadAirports(const string& filename, Graph& graph) {
    ifstream file(filename.c_str());
    if (!file.is_open()) {
        printError("Could not open " + filename + ". No airports were loaded.");
        return false;
    }

    string line;
    int lineNumber = 0;
    int loaded = 0;
    int skipped = 0;
    bool firstRecord = true;

    while (getline(file, line)) {
        lineNumber++;
        if (lineNumber == 1) {
            removeByteOrderMark(line);
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }

        string fields[4];
        int fieldCount = splitLine(line, fields, 4);

        if (firstRecord) {
            firstRecord = false;
            if (toLower(fields[0]) == "code") {
                continue;
            }
        }

        if (fieldCount != 4) {
            warnLine(filename, lineNumber, "expected 4 fields but found " + intToString(fieldCount));
            skipped++;
            continue;
        }

        string code = toUpper(fields[0]);
        if (!isValidAirportCode(code)) {
            warnLine(filename, lineNumber, "invalid airport code '" + fields[0] + "'");
            skipped++;
            continue;
        }
        if (fields[1].empty() || fields[2].empty() || fields[3].empty()) {
            warnLine(filename, lineNumber, "name, city and country must not be empty");
            skipped++;
            continue;
        }
        if (graph.findAirport(code) != nullptr) {
            warnLine(filename, lineNumber, "duplicate airport code " + code);
            skipped++;
            continue;
        }

        Airport airport;
        airport.code = code;
        airport.name = fields[1];
        airport.city = fields[2];
        airport.country = fields[3];
        graph.addAirport(airport);
        loaded++;
    }

    if (loaded == 0 && skipped == 0) {
        printWarning(filename + " is empty. No airports were loaded.");
        return false;
    }
    printInfo("Loaded " + intToString(loaded) + " airports from " + filename +
              " (" + intToString(skipped) + " invalid records skipped).");
    return loaded > 0;
}

bool loadFlights(const string& filename, Graph& graph) {
    ifstream file(filename.c_str());
    if (!file.is_open()) {
        printError("Could not open " + filename + ". No flights were loaded.");
        return false;
    }

    string line;
    int lineNumber = 0;
    int loaded = 0;
    int skipped = 0;
    bool firstRecord = true;

    while (getline(file, line)) {
        lineNumber++;
        if (lineNumber == 1) {
            removeByteOrderMark(line);
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }

        string fields[6];
        int fieldCount = splitLine(line, fields, 6);

        if (firstRecord) {
            firstRecord = false;
            if (toLower(fields[0]) == "flightid") {
                continue;
            }
        }

        if (fieldCount != 6) {
            warnLine(filename, lineNumber, "expected 6 fields but found " + intToString(fieldCount));
            skipped++;
            continue;
        }

        string flightId = toUpper(fields[0]);
        string sourceCode = toUpper(fields[1]);
        string destinationCode = toUpper(fields[2]);
        double price;
        int duration;
        int seatCapacity;

        if (!isValidFlightId(flightId)) {
            warnLine(filename, lineNumber, "invalid flight ID '" + fields[0] + "'");
        } else if (graph.findFlight(flightId) != nullptr) {
            warnLine(filename, lineNumber, "duplicate flight ID " + flightId);
        } else if (graph.findAirport(sourceCode) == nullptr) {
            warnLine(filename, lineNumber, "unknown source airport '" + fields[1] + "'");
        } else if (graph.findAirport(destinationCode) == nullptr) {
            warnLine(filename, lineNumber, "unknown destination airport '" + fields[2] + "'");
        } else if (sourceCode == destinationCode) {
            warnLine(filename, lineNumber, "source and destination are the same");
        } else if (!parseDouble(fields[3], price) || price <= 0) {
            warnLine(filename, lineNumber, "invalid price '" + fields[3] + "'");
        } else if (!parseInt(fields[4], duration) || duration <= 0) {
            warnLine(filename, lineNumber, "invalid duration '" + fields[4] + "'");
        } else if (!parseInt(fields[5], seatCapacity) || seatCapacity <= 0) {
            warnLine(filename, lineNumber, "invalid seat capacity '" + fields[5] + "'");
        } else {
            graph.addFlight(flightId, sourceCode, destinationCode, price, duration, seatCapacity);
            loaded++;
            continue;
        }
        skipped++;
    }

    if (loaded == 0 && skipped == 0) {
        printWarning(filename + " is empty. No flights were loaded.");
        return false;
    }
    printInfo("Loaded " + intToString(loaded) + " flights from " + filename +
              " (" + intToString(skipped) + " invalid records skipped).");
    return loaded > 0;
}

bool saveAirports(const string& filename, Graph& graph) {
    ofstream file(filename.c_str());
    if (!file.is_open()) {
        printError("Could not write to " + filename + ".");
        return false;
    }
    file << "Code,Name,City,Country\n";
    for (int i = 0; i < graph.getAirportCount(); i++) {
        Airport& airport = graph.getAirportAt(i);
        file << airport.code << "," << airport.name << "," << airport.city << "," << airport.country << "\n";
    }
    return true;
}

// Saves the network only; bookings are not persisted.
bool saveFlights(const string& filename, Graph& graph) {
    ofstream file(filename.c_str());
    if (!file.is_open()) {
        printError("Could not write to " + filename + ".");
        return false;
    }
    file << "FlightID,Source,Destination,Price,DurationMinutes,Capacity\n";
    for (int i = 0; i < graph.getAirportCount(); i++) {
        for (FlightNode* node = graph.getFlightsFromIndex(i); node != nullptr; node = node->next) {
            Flight* flight = node->flight;
            file << flight->flightId << "," << flight->sourceCode << "," << flight->destinationCode << ","
                 << fixed << setprecision(2) << flight->price << ","
                 << flight->duration << "," << flight->capacity << "\n";
        }
    }
    return true;
}
