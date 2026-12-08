# AeroLink

**A flight route planner and booking system built on hand-written data structures in C++, with a desktop GUI powered by [raylib](https://www.raylib.com/).**

AeroLink models an airline network as a graph. It finds the cheapest, fastest, or fewest-stops route between two airports, books passengers onto multi-leg itineraries, manages waitlists when flights fill up, and lets you undo bookings and cancellations. The core data structures (graph, hash table, trie, min-heap, linked list, queue, stack) are all implemented from scratch rather than taken from the STL containers.

---

## Features

- **Route search**: three strategies between any two airports
  - *Cheapest* (Dijkstra, weighted by price)
  - *Fastest* (Dijkstra, weighted by duration)
  - *Fewest stops* (BFS)
- **Booking system**: book a passenger onto a whole route. A booking is `CONFIRMED` only if every leg has a seat, otherwise it is `WAITLISTED`.
- **Waitlists**: each flight has a FIFO waitlist. When a booking is cancelled, freed seats are automatically given to the next people in line.
- **Undo (Ctrl+Z)**: reverses the last booking or cancellation, including putting promoted passengers back on the waitlist.
- **Duplicate-booking protection**: the same passenger can't book the same set of flights twice.
- **Autocomplete**: type an airport code, name, or city and get suggestions from a trie.
- **Network management**: add or remove airports and flights from the GUI. Removals are blocked or confirmed when passengers would be affected.
- **CSV persistence**: the network loads from and saves to plain CSV files.
- **Built-in benchmark**: times Dijkstra, BFS, and hash-table lookups on random networks of growing size.

---

## Data structures and algorithms

| Component | Where | Used for |
|---|---|---|
| Adjacency-list graph | `Graph.h/.cpp` | Airports are vertices, flights are directed weighted edges |
| Dijkstra's algorithm | `Graph.cpp` | Cheapest and fastest routes |
| Breadth-first search | `Graph.cpp` | Fewest-stops route |
| Binary min-heap | `MinHeap.h/.cpp` | Priority queue for Dijkstra |
| Hash table (separate chaining) | `HashTable.h` | O(1) lookup of airports, flights, and bookings by ID |
| Trie | `Trie.h/.cpp` | Airport autocomplete by code, name, or city |
| Queue | `Queue.h` | Per-flight FIFO waitlists |
| Stack | `Stack.h` | Undo history |
| Linked list | `LinkedList.h` | Routes, booking legs, booking history |

---

## Project structure

```
Aero-Link/
└── AeroLink/
    ├── data/
    │   ├── airports.csv      # 20 airports
    │   └── flights.csv       # 50 flights
    ├── include/              # Headers for the core library
    ├── src/                  # Core logic (no GUI dependencies)
    │   ├── Graph.cpp
    │   ├── BookingSystem.cpp
    │   ├── MinHeap.cpp
    │   ├── Trie.cpp
    │   ├── CSVHandler.cpp
    │   ├── Benchmark.cpp
    │   └── Utils.cpp
    ├── gui/                  # raylib front end + CMake project
    │   ├── main.cpp
    │   ├── App.cpp / App.h
    │   ├── Ui.cpp / Ui.h
    │   ├── CMakeLists.txt
    │   └── CMakePresets.json
    └── external/raylib/      # Prebuilt raylib 5.5 (Windows, mingw-w64)
```

The core (`src/` and `include/`) is independent of the GUI. The GUI only draws things and reacts to input, and all real work is done by `Graph` and `BookingSystem`.

---

## Getting started

### Prerequisites

- A C++11 compiler
- [CMake](https://cmake.org/) 3.16 or newer
- **Windows:** a **64-bit** mingw-w64 toolchain such as [w64devkit](https://github.com/skeeto/w64devkit). The bundled raylib is a 64-bit mingw-w64 build, so the old 32-bit MinGW won't link against it.
- **Linux/macOS:** raylib 5.0+ installed on your system (the bundled library is Windows-only)

### Build on Windows (w64devkit)

Adjust the compiler paths to wherever you installed w64devkit:

```bash
cd AeroLink
cmake -S gui -B build-gui -G "MinGW Makefiles" ^
  -DCMAKE_C_COMPILER=D:/w64devkit/bin/gcc.exe ^
  -DCMAKE_CXX_COMPILER=D:/w64devkit/bin/g++.exe
cmake --build build-gui
```

Alternatively, if you have w64devkit at `D:/w64devkit`, you can use the included preset:

```bash
cd AeroLink/gui
cmake --preset w64devkit
cmake --build ../build
```

### Build on Linux / macOS

```bash
# Install raylib first (e.g. via your package manager or from source)
cd AeroLink
cmake -S gui -B build-gui
cmake --build build-gui
```

If raylib is installed in a non-standard location, point CMake at it with `-DCMAKE_PREFIX_PATH=<prefix>`.

### Run

Run the `AeroLinkGUI` executable. On startup it looks for a `data/` folder containing `airports.csv`, searching the working directory, the executable's folder, and up to six folders above it, so it works whether you launch it from the project root or from a build directory.

---

## Using the app

The window has six tabs:

| Tab | What it does |
|---|---|
| **Find & Book Route** | Pick *From* and *To* (with autocomplete), choose Cheapest / Fastest / Fewest Stops, then enter a passenger name and book the result |
| **Bookings** | Look up a booking by ID (e.g. `BK1001`), view its details, or cancel it |
| **Waitlists** | See every waitlisted booking and its position per flight |
| **Airports** | Search, add, and remove airports |
| **Flights** | Add and remove flights, with live seat availability |
| **Benchmark** | Run timing tests on randomly generated networks |

### Keyboard shortcuts

| Shortcut | Action |
|---|---|
| `Ctrl+Z` | Undo last booking or cancellation |
| `Ctrl+S` | Save the network to the CSV files |
| `Ctrl+Tab` | Next tab (`Ctrl+Shift+Tab` for previous) |

> **Note:** Saving writes the current airports and flights back to `airports.csv` and `flights.csv`. Bookings themselves are held in memory for the session and are not saved to disk.

---

## Data format

**`data/airports.csv`**

```csv
Code,Name,City,Country
LHE,Allama Iqbal International,Lahore,Pakistan
DXB,Dubai International,Dubai,UAE
```

**`data/flights.csv`**

```csv
FlightID,Source,Destination,Price,DurationMinutes,Capacity
AL101,LHE,DXB,180,195,2
AL103,LHE,ISB,60,60,80
```

Flights are **directed**, so a return trip needs its own row (e.g. `AL102` is `DXB → LHE`). Fields must not contain commas.

The sample network covers 20 airports across Pakistan, the Gulf, Turkey, Europe, North America, and Asia-Pacific. Some flights have deliberately low capacity (for example `AL101` has only 2 seats), which makes it easy to try out the waitlist and undo features.

---

## Benchmark

The Benchmark tab builds random networks of increasing size, then times:

- 200 route queries each for Dijkstra and BFS
- 1,000,000 hash-table lookups

Results are shown as a text table. The window will briefly freeze while it runs.

---

## Roadmap ideas

- Persist bookings to disk
- Cross-platform prebuilt raylib binaries
- Filter route searches by date or maximum price
- Unit tests for the core library

---

## Acknowledgements

- [raylib](https://www.raylib.com/) for the windowing and rendering (bundled under its own license in `external/raylib/`)

## Author

Created by [TahaOmer0410](https://github.com/TahaOmer0410).
