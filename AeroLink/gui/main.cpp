// AeroLink GUI entry point (raylib).

#include <string>

#include "raylib.h"
#include "App.h"
#include "Graph.h"
#include "BookingSystem.h"
#include "CSVHandler.h"
#include "Utils.h"

// Returns the folder above path ("" when there is none).
static std::string parentFolder(const std::string& path) {
    std::string folder = path;
    while (!folder.empty() && (folder[folder.size() - 1] == '/' || folder[folder.size() - 1] == '\\')) {
        folder.erase(folder.size() - 1);
    }
    size_t slash = folder.find_last_of("/\\");
    if (slash == std::string::npos) {
        return "";
    }
    return folder.substr(0, slash);
}

// The exe may be run from a build folder, so also search its folder and the folders above it.
static std::string findDataFolder() {
    std::string candidates[7];
    int count = 0;
    candidates[count++] = GetWorkingDirectory();
    std::string folder = GetApplicationDirectory();
    for (int i = 0; i < 6 && !folder.empty(); i++) {
        candidates[count++] = folder;
        folder = parentFolder(folder);
    }
    for (int i = 0; i < count; i++) {
        std::string base = candidates[i];
        while (!base.empty() && (base[base.size() - 1] == '/' || base[base.size() - 1] == '\\')) {
            base.erase(base.size() - 1);
        }
        if (FileExists((base + "/data/airports.csv").c_str())) {
            return base + "/data";
        }
    }
    return std::string(GetWorkingDirectory()) + "/data";
}

int main() {
    Graph graph;
    BookingSystem bookingSystem(graph);
    std::string dataFolder = findDataFolder();

    loadAirports(dataFolder + "/airports.csv", graph);
    loadFlights(dataFolder + "/flights.csv", graph);
    printInfo("Loaded " + intToString(graph.getAirportCount()) + " airports and " +
              intToString(graph.getFlightCount()) + " flights from " + dataFolder);

    App app(graph, bookingSystem, dataFolder);
    app.run();
    return 0;
}
