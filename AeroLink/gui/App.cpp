#include "App.h"

#include <sstream>

#include "Utils.h"
#include "CSVHandler.h"
#include "Benchmark.h"

using namespace std;

static const int ROUTE_CHEAPEST = 1;
static const int ROUTE_FASTEST = 2;
static const int ROUTE_FEWEST_STOPS = 3;

static const float HEADER_HEIGHT = 54;
static const float TAB_HEIGHT = 40;
static const float LOG_HEIGHT = 172;
static const float STATUS_HEIGHT = 28;
static const float MARGIN = 16;
static const float GAP = 12;
static const float FIELD_HEIGHT = 34;
static const float SUGGESTION_HEIGHT = 28;

static Color statusColor(const string& status) {
    if (status == STATUS_CONFIRMED) {
        return theme::SUCCESS;
    }
    if (status == STATUS_WAITLISTED) {
        return theme::WARNING;
    }
    return theme::DANGER;
}

static void setupTable(TableData& table, const char* const* headers, const float* widths, int columns) {
    table.columns = columns;
    for (int i = 0; i < columns; i++) {
        table.headers[i] = headers[i];
        table.widths[i] = widths[i];
    }
}

// Seats-left cell: red when the flight is full, green otherwise.
static void setSeatsCell(TableData& table, int row, int column, Flight* flight, bool writeFull) {
    string text = intToString(flight->availableSeats);
    if (flight->isFull()) {
        table.set(row, column, writeFull ? "FULL" : text, theme::DANGER);
    } else {
        table.set(row, column, text, theme::SUCCESS);
    }
}

App::App(Graph& networkGraph, BookingSystem& bookings, const string& folder)
    : graph(networkGraph), bookingSystem(bookings), dataFolder(folder), currentTab(TAB_ROUTES),
      lastRouteType(ROUTE_CHEAPEST), confirmAction(CONFIRM_NONE), openDropdown(nullptr),
      log(500), canBook(false), benchmarkCountdown(0) {
    dropdownRect = Rectangle{0, 0, 0, 0};
    log.autoScroll = true;
    routeSummaryText = "No route searched yet.";

    const char* routeHeaders[] = {"Leg", "Flight", "From", "To", "Price", "Duration", "Seats left", "Waitlist"};
    const float routeWidths[] = {0.06f, 0.12f, 0.10f, 0.10f, 0.14f, 0.16f, 0.16f, 0.16f};
    setupTable(routeTable, routeHeaders, routeWidths, 8);

    const char* airportHeaders[] = {"Code", "Name", "City", "Country", "Outgoing flights"};
    const float airportWidths[] = {0.10f, 0.40f, 0.18f, 0.16f, 0.16f};
    setupTable(airportTable, airportHeaders, airportWidths, 5);

    const char* flightHeaders[] = {"Flight", "From", "To", "Price", "Duration", "Capacity", "Seats left", "Waitlist"};
    const float flightWidths[] = {0.12f, 0.10f, 0.10f, 0.14f, 0.14f, 0.12f, 0.14f, 0.14f};
    setupTable(flightTable, flightHeaders, flightWidths, 8);

    const char* bookingHeaders[] = {"ID", "Passenger", "Route", "Status", "Total price"};
    const float bookingWidths[] = {0.16f, 0.27f, 0.20f, 0.19f, 0.18f};
    setupTable(bookingTable, bookingHeaders, bookingWidths, 5);

    const char* waitlistHeaders[] = {"Flight / Position", "Booking", "Passenger"};
    const float waitlistWidths[] = {0.45f, 0.20f, 0.35f};
    setupTable(waitlistTable, waitlistHeaders, waitlistWidths, 3);

    passengerName.maxLength = 60;
    airportSearch.maxLength = 40;
    newAirportCode.maxLength = 3;
    newAirportName.maxLength = 60;
    newAirportCity.maxLength = 40;
    newAirportCountry.maxLength = 40;
    newFlightId.maxLength = 10;
    newFlightPrice.maxLength = 9;
    newFlightDuration.maxLength = 5;
    newFlightSeats.maxLength = 5;
    newFlightPrice.set("200");
    newFlightDuration.set("120");
    newFlightSeats.set("100");
    bookingSearch.maxLength = 20;
}

App::~App() {}

// Opens the window and keeps drawing frames until it is closed.
void App::run() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1180, 800, "AeroLink - Flight Booking & Route-Finding System");
    SetWindowMinSize(960, 660);
    SetExitKey(KEY_NULL);  // Esc closes dialogs, not the window
    SetTargetFPS(60);
    ui.load();
    refreshAll();

    while (!WindowShouldClose()) {
        frame();
    }

    ui.unload();
    CloseWindow();
}

// Draws one frame (about 60 times a second).
void App::frame() {
    // Remember where last frame's autocomplete list was, so it can block clicks underneath.
    ui.hasBlockRect = openDropdown != nullptr;
    ui.blockRect = dropdownRect;
    openDropdown = nullptr;
    ui.inputLayer = confirmAction != CONFIRM_NONE ? 1 : 0;

    ui.beginFrame();
    showNewMessages();
    handleShortcuts();

    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();

    BeginDrawing();
    ClearBackground(theme::BACKGROUND);

    float contentTop = HEADER_HEIGHT + TAB_HEIGHT + GAP;
    float logTop = height - STATUS_HEIGHT - LOG_HEIGHT - GAP;
    Rectangle content = {MARGIN, contentTop, width - 2 * MARGIN, logTop - contentTop - GAP};

    switch (currentTab) {
        case TAB_ROUTES:    drawRoutesTab(content); break;
        case TAB_BOOKINGS:  drawBookingsTab(content); break;
        case TAB_WAITLISTS: drawWaitlistsTab(content); break;
        case TAB_AIRPORTS:  drawAirportsTab(content); break;
        case TAB_FLIGHTS:   drawFlightsTab(content); break;
        case TAB_BENCHMARK: drawBenchmarkTab(content); break;
    }

    drawLog(Rectangle{MARGIN, logTop, width - 2 * MARGIN, LOG_HEIGHT});
    drawStatusBar(width, height);
    drawHeader(width);
    drawTabs(width);
    drawDropdown();
    if (confirmAction != CONFIRM_NONE) {
        ui.layer = 1;
        drawConfirmDialog(width, height);
        ui.layer = 0;
    }

    ui.endFrame();
    EndDrawing();

    // The benchmark blocks for a few seconds, so it runs after the frame is shown.
    if (benchmarkCountdown > 0) {
        benchmarkCountdown--;
        if (benchmarkCountdown == 0) {
            string report = runBenchmark();
            benchmarkOutput.setText(report);
            printInfo("Benchmark finished.");
        }
    }
}

void App::handleShortcuts() {
    if (confirmAction != CONFIRM_NONE) {
        return;
    }
    bool control = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (control && IsKeyPressed(KEY_S)) {
        saveNetwork();
    }
    // Don't undo a booking when the user only meant to undo some typing.
    if (control && IsKeyPressed(KEY_Z) && ui.focus == nullptr) {
        undoLastAction();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        ui.focus = nullptr;
    }
    if (control && IsKeyPressed(KEY_TAB)) {
        bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        currentTab = (currentTab + (shift ? TAB_COUNT - 1 : 1)) % TAB_COUNT;
        ui.focus = nullptr;
    }
}

void App::drawHeader(float width) {
    DrawRectangle(0, 0, (int)width, (int)HEADER_HEIGHT, theme::HEADER_BAR);
    ui.boldText("AeroLink", MARGIN, (HEADER_HEIGHT - ui.fontSize) / 2 - 1, WHITE);
    float titleWidth = MeasureTextEx(ui.bold, "AeroLink", ui.fontSize, 0).x;
    ui.text("Flight Booking & Route-Finding System", MARGIN + titleWidth + 14,
            (HEADER_HEIGHT - ui.fontSize) / 2 - 1, Color{164, 180, 210, 255});

    float buttonY = (HEADER_HEIGHT - 34) / 2;
    Rectangle save = {width - MARGIN - 210, buttonY, 210, 34};
    Rectangle undo = {save.x - 10 - 190, buttonY, 190, 34};
    if (ui.button(undo, "Undo last action  (Ctrl+Z)", bookingSystem.getUndoCount() > 0)) {
        undoLastAction();
    }
    if (ui.button(save, "Save network  (Ctrl+S)")) {
        saveNetwork();
    }
}

void App::drawTabs(float width) {
    static const char* names[TAB_COUNT] = {"Find & Book Route", "Bookings", "Waitlists",
                                          "Airports", "Flights", "Benchmark"};
    DrawRectangle(0, (int)HEADER_HEIGHT, (int)width, (int)TAB_HEIGHT, theme::PANEL);
    DrawRectangle(0, (int)(HEADER_HEIGHT + TAB_HEIGHT - 1), (int)width, 1, theme::BORDER);
    float x = MARGIN - 4;
    for (int i = 0; i < TAB_COUNT; i++) {
        float tabWidth = MeasureTextEx(ui.bold, names[i], ui.fontSize, 0).x + 36;
        if (ui.tab(Rectangle{x, HEADER_HEIGHT, tabWidth, TAB_HEIGHT}, names[i], currentTab == i)) {
            currentTab = i;
        }
        x += tabWidth;
    }
}

void App::drawLog(Rectangle area) {
    ui.panel(area, "Activity log");
    Rectangle view = {area.x + 10, area.y + 36, area.width - 20, area.height - 46};
    ui.textView(view, log, false, "Messages from the core modules appear here.");
}

void App::drawStatusBar(float width, float height) {
    float y = height - STATUS_HEIGHT;
    DrawRectangle(0, (int)y, (int)width, (int)STATUS_HEIGHT, theme::PANEL);
    DrawRectangle(0, (int)y, (int)width, 1, theme::BORDER);
    float textY = y + (STATUS_HEIGHT - ui.fontSize) / 2 - 1;
    ui.text("Ctrl+Z undo   |   Ctrl+S save   |   Ctrl+Tab next tab", MARGIN, textY, theme::MUTED);
    string summary = "Airports: " + intToString(graph.getAirportCount()) +
                     "    Flights: " + intToString(graph.getFlightCount()) +
                     "    Bookings: " + intToString(bookingSystem.getBookingHistory().size()) +
                     "    Undo steps: " + intToString(bookingSystem.getUndoCount());
    ui.text(summary, width - MARGIN - ui.measure(summary), textY, theme::TEXT);
}

// Breaks a message into lines that fit in the dialog. Returns how many lines it made.
static int wrapText(const Ui& ui, const string& text, float maxWidth, string lines[], int maxLines) {
    int count = 0;
    string current;
    size_t i = 0;
    while (i <= text.size() && count < maxLines) {
        if (i == text.size() || text[i] == '\n') {
            lines[count++] = current;
            current = "";
            i++;
            continue;
        }
        size_t end = i;
        while (end < text.size() && text[end] != ' ' && text[end] != '\n') {
            end++;
        }
        string word = text.substr(i, end - i);
        string candidate = current.empty() ? word : current + " " + word;
        if (!current.empty() && ui.measure(candidate) > maxWidth) {
            lines[count++] = current;
            current = word;
        } else {
            current = candidate;
        }
        i = end;
        if (i < text.size() && text[i] == ' ') {
            i++;
        }
    }
    return count;
}

void App::drawConfirmDialog(float width, float height) {
    DrawRectangle(0, 0, (int)width, (int)height, Color{15, 23, 42, 120});

    float boxWidth = 500;
    string lines[16];
    int lineCount = wrapText(ui, confirmMessage, boxWidth - 48, lines, 16);
    float lineHeight = ui.fontSize + 6;
    float boxHeight = 64 + lineCount * lineHeight + 70;
    Rectangle box = {(width - boxWidth) / 2, (height - boxHeight) / 2, boxWidth, boxHeight};

    DrawRectangleRounded(Rectangle{box.x + 3, box.y + 5, box.width, box.height}, 0.04f, 6, Color{0, 0, 0, 40});
    DrawRectangleRounded(box, 0.04f, 6, theme::PANEL);
    ui.boldText(confirmTitle, box.x + 24, box.y + 22);
    for (int i = 0; i < lineCount; i++) {
        ui.text(lines[i], box.x + 24, box.y + 60 + i * lineHeight);
    }

    Rectangle yes = {box.x + box.width - 24 - 110, box.y + box.height - 54, 110, 34};
    Rectangle no = {yes.x - 10 - 110, yes.y, 110, 34};
    bool accept = ui.button(yes, "Yes", true, true) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    bool reject = ui.button(no, "No") || IsKeyPressed(KEY_ESCAPE);
    if (accept) {
        confirmAccepted();
    } else if (reject) {
        if (confirmAction == CONFIRM_WAITLIST_BOOKING) {
            printInfo("No booking was made.");
        }
        confirmAction = CONFIRM_NONE;
    }
}

void App::askConfirm(int action, const string& title, const string& message, const string& target) {
    confirmAction = action;
    confirmTitle = title;
    confirmMessage = message;
    confirmTarget = target;
    ui.focus = nullptr;
}

void App::confirmAccepted() {
    int action = confirmAction;
    confirmAction = CONFIRM_NONE;
    if (action == CONFIRM_WAITLIST_BOOKING) {
        bookCurrentRoute(true);
    } else if (action == CONFIRM_REMOVE_AIRPORT) {
        graph.removeAirport(confirmTarget);
        printSuccess("Airport " + confirmTarget + " and its flights were removed.");
        networkChanged();
    } else if (action == CONFIRM_CANCEL_BOOKING) {
        bookingSystem.cancelBooking(confirmTarget);
        refreshAll();
        showBookingDetails(confirmTarget);
    }
}

void App::label(const string& text, float x, float y) {
    ui.text(text, x, y, theme::MUTED);
}

void App::airportField(Rectangle area, AirportField& field) {
    if (ui.textField(area, field.buffer, "Code, name or city (e.g. lo, kar, dubai)")) {
        updateSuggestions(field);
    }
    if (!ui.isFocused(field.buffer)) {
        field.open = false;
        return;
    }
    if (ui.canType() && field.open && field.suggestionCount > 0) {
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) {
            field.highlighted = (field.highlighted + 1) % field.suggestionCount;
        }
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) {
            field.highlighted--;
            if (field.highlighted < 0) {
                field.highlighted = field.suggestionCount - 1;  // wrap around to the bottom
            }
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            field.open = false;
        }
        if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_TAB)) &&
            field.highlighted >= 0) {
            field.buffer.set(field.labels[field.highlighted]);
            field.open = false;
        }
    }
    // Show the list under the box, or above it if there is no room below.
    if (field.open && field.suggestionCount > 0) {
        openDropdown = &field;
        float dropWidth = area.width < 380 ? 380 : area.width;
        float dropHeight = field.suggestionCount * SUGGESTION_HEIGHT + 8;
        float y = area.y + area.height + 2;
        if (y + dropHeight > GetScreenHeight() - 4) {
            y = area.y - dropHeight - 2;
        }
        dropdownRect = Rectangle{area.x, y, dropWidth, dropHeight};
    }
}

void App::drawDropdown() {
    if (openDropdown == nullptr) {
        return;
    }
    AirportField& field = *openDropdown;
    ui.drawingOverlay = true;
    Rectangle r = dropdownRect;
    DrawRectangleRounded(Rectangle{r.x + 2, r.y + 4, r.width, r.height}, 0.05f, 6, Color{0, 0, 0, 35});
    DrawRectangleRounded(r, 0.05f, 6, theme::PANEL);
    DrawRectangleRoundedLinesEx(r, 0.05f, 6, 1, theme::BORDER);
    for (int i = 0; i < field.suggestionCount; i++) {
        Rectangle item = {r.x + 4, r.y + 4 + i * SUGGESTION_HEIGHT, r.width - 8, SUGGESTION_HEIGHT};
        bool over = ui.hover(item);
        if (over || i == field.highlighted) {
            DrawRectangleRounded(item, 0.2f, 6, over ? theme::ACCENT_SOFT : Color{232, 238, 248, 255});
        }
        ui.text(ui.fit(ui.font, ui.fontSize, field.labels[i], item.width - 16), item.x + 8,
                item.y + (SUGGESTION_HEIGHT - ui.fontSize) / 2 - 1);
        // Pick on mouse press, not release: the press also takes focus away from the text box,
        // and the list closes when the box loses focus.
        if (ui.pressed(item)) {
            field.buffer.set(field.labels[i]);
            field.open = false;
        }
    }
    ui.drawingOverlay = false;
}

void App::updateSuggestions(AirportField& field) {
    string results[MAX_SUGGESTIONS];
    int count = graph.getSuggestions(trim(field.buffer.text), results, MAX_SUGGESTIONS);
    field.suggestionCount = 0;
    for (int i = 0; i < count; i++) {
        Airport* airport = graph.findAirport(results[i]);
        if (airport != nullptr) {
            field.labels[field.suggestionCount++] = airport->code + " - " + airport->name + " (" + airport->city + ")";
        }
    }
    field.highlighted = -1;
    field.open = field.suggestionCount > 0;
}

string App::selectedCode(const AirportField& field) {
    // Text is either a plain code ("lhr") or a picked suggestion ("LHR - ...").
    string text = trim(field.buffer.text);
    size_t space = text.find(' ');
    if (space != string::npos) {
        text = text.substr(0, space);
    }
    text = toUpper(text);
    if (graph.findAirport(text) == nullptr) {
        return "";
    }
    return text;
}

void App::drawRoutesTab(Rectangle area) {
    // Panel 1 is at the top, panel 3 at the bottom and panel 2 fills the space between.
    // Panel 1 is drawn last so its autocomplete lists are not hidden behind panel 2.
    Rectangle searchBox = {area.x, area.y, area.width, 176};
    Rectangle bookBox = {area.x, area.y + area.height - 76, area.width, 76};
    Rectangle resultBox = {area.x, searchBox.y + searchBox.height + GAP, area.width,
                           bookBox.y - GAP - (searchBox.y + searchBox.height + GAP)};

    ui.panel(resultBox, "2. Result");
    float summaryY = resultBox.y + 38;
    if (!routeSummaryTitle.empty()) {
        ui.boldText(routeSummaryTitle, resultBox.x + 14, summaryY, theme::ACCENT);
        float titleWidth = MeasureTextEx(ui.bold, routeSummaryTitle.c_str(), ui.fontSize, 0).x;
        size_t newline = routeSummaryText.find('\n');
        ui.text(routeSummaryText.substr(0, newline), resultBox.x + 14 + titleWidth + 8, summaryY);
        if (newline != string::npos) {
            ui.text(routeSummaryText.substr(newline + 1), resultBox.x + 14, summaryY + 24, theme::MUTED);
        }
    } else {
        ui.text(routeSummaryText, resultBox.x + 14, summaryY, theme::MUTED);
    }
    ui.table(Rectangle{resultBox.x + 12, resultBox.y + 92, resultBox.width - 24, resultBox.height - 104},
             routeTable);

    ui.panel(bookBox, "3. Book this route");
    float bookY = bookBox.y + 30;
    label("Passenger:", bookBox.x + 14, bookY + 7);
    Rectangle nameField = {bookBox.x + 100, bookY, bookBox.width - 100 - 152, FIELD_HEIGHT};
    bool submitted = false;
    ui.textField(nameField, passengerName, "Passenger name", &submitted);
    if (ui.button(Rectangle{bookBox.x + bookBox.width - 138, bookY, 124, FIELD_HEIGHT}, "Book", canBook, true) ||
        (submitted && canBook)) {
        bookCurrentRoute(false);
    }

    ui.panel(searchBox, "1. Choose airports and a search");
    float fieldX = searchBox.x + 70;
    float fieldWidth = searchBox.width - 70 - 14;
    if (fieldWidth > 560) {
        fieldWidth = 560;
    }
    float buttonY = searchBox.y + 128;
    float buttonWidth = (searchBox.width - 28 - 20) / 3;
    if (buttonWidth > 260) {
        buttonWidth = 260;
    }
    if (ui.button(Rectangle{searchBox.x + 14, buttonY, buttonWidth, FIELD_HEIGHT}, "Cheapest (Dijkstra on price)")) {
        findRoute(ROUTE_CHEAPEST);
    }
    if (ui.button(Rectangle{searchBox.x + 24 + buttonWidth, buttonY, buttonWidth, FIELD_HEIGHT},
                  "Fastest (Dijkstra on time)")) {
        findRoute(ROUTE_FASTEST);
    }
    if (ui.button(Rectangle{searchBox.x + 34 + 2 * buttonWidth, buttonY, buttonWidth, FIELD_HEIGHT},
                  "Fewest stops (BFS)")) {
        findRoute(ROUTE_FEWEST_STOPS);
    }
    label("From:", searchBox.x + 14, searchBox.y + 45);
    label("To:", searchBox.x + 14, searchBox.y + 87);
    // "To" is drawn before "From" because the From list opens on top of the To box.
    airportField(Rectangle{fieldX, searchBox.y + 80, fieldWidth, FIELD_HEIGHT}, routeTo);
    airportField(Rectangle{fieldX, searchBox.y + 38, fieldWidth, FIELD_HEIGHT}, routeFrom);
}

void App::drawBookingsTab(Rectangle area) {
    float y = area.y;
    label("View booking:", area.x, y + 7);
    bool submitted = false;
    ui.textField(Rectangle{area.x + 110, y, 360, FIELD_HEIGHT}, bookingSearch,
                 "Booking ID, e.g. BK1001 (hash table lookup)", &submitted);
    if (ui.button(Rectangle{area.x + 480, y, 90, FIELD_HEIGHT}, "Find") || submitted) {
        findBookingById();
    }

    float listTop = y + FIELD_HEIGHT + GAP;
    float listHeight = area.height - (FIELD_HEIGHT + GAP) * 2;
    float tableWidth = (area.width - GAP) * 0.58f;
    if (ui.table(Rectangle{area.x, listTop, tableWidth, listHeight}, bookingTable)) {
        showBookingDetails(bookingTable.selectedId());
    }
    ui.textView(Rectangle{area.x + tableWidth + GAP, listTop, area.width - tableWidth - GAP, listHeight},
                bookingDetails, true, "Select a booking to see its itinerary.");

    float buttonY = area.y + area.height - FIELD_HEIGHT;
    if (ui.button(Rectangle{area.x, buttonY, 220, FIELD_HEIGHT}, "Cancel selected booking",
                  !bookingTable.selectedId().empty())) {
        cancelSelectedBooking();
    }
    if (ui.button(Rectangle{area.x + 230, buttonY, 180, FIELD_HEIGHT}, "Undo last action",
                  bookingSystem.getUndoCount() > 0)) {
        undoLastAction();
    }
}

void App::drawWaitlistsTab(Rectangle area) {
    ui.text("Each full flight keeps a FIFO queue. The first passenger is promoted automatically "
            "when a seat is released.", area.x, area.y + 4, theme::MUTED);
    ui.table(Rectangle{area.x, area.y + 34, area.width, area.height - 34}, waitlistTable);
}

void App::drawAirportsTab(Rectangle area) {
    label("Search:", area.x, area.y + 7);
    if (ui.textField(Rectangle{area.x + 70, area.y, area.width - 70, FIELD_HEIGHT}, airportSearch,
                     "Autocomplete (Trie): type a prefix of a code, name or city")) {
        refreshAirports();
    }

    float addHeight = 92;
    float tableTop = area.y + FIELD_HEIGHT + GAP;
    float addTop = area.y + area.height - FIELD_HEIGHT - GAP - addHeight;
    ui.table(Rectangle{area.x, tableTop, area.width, addTop - GAP - tableTop}, airportTable);

    Rectangle addBox = {area.x, addTop, area.width, addHeight};
    ui.panel(addBox, "Add airport");
    float rowY = addBox.y + 44;
    float x = addBox.x + 14;
    float free = addBox.width - 28 - 130 - 100 - 4 * 10;
    ui.textField(Rectangle{x, rowY, 130, FIELD_HEIGHT}, newAirportCode, "Code (3 letters)");
    x += 140;
    ui.textField(Rectangle{x, rowY, free * 0.5f, FIELD_HEIGHT}, newAirportName, "Name");
    x += free * 0.5f + 10;
    ui.textField(Rectangle{x, rowY, free * 0.25f, FIELD_HEIGHT}, newAirportCity, "City");
    x += free * 0.25f + 10;
    bool submitted = false;
    ui.textField(Rectangle{x, rowY, free * 0.25f, FIELD_HEIGHT}, newAirportCountry, "Country", &submitted);
    x += free * 0.25f + 10;
    if (ui.button(Rectangle{x, rowY, 100, FIELD_HEIGHT}, "Add", true, true) || submitted) {
        addAirport();
    }

    if (ui.button(Rectangle{area.x, area.y + area.height - FIELD_HEIGHT, 230, FIELD_HEIGHT},
                  "Remove selected airport", !airportTable.selectedId().empty())) {
        removeSelectedAirport();
    }
}

void App::drawFlightsTab(Rectangle area) {
    float addHeight = 100;
    float addTop = area.y + area.height - FIELD_HEIGHT - GAP - addHeight;
    ui.table(Rectangle{area.x, area.y, area.width, addTop - GAP - area.y}, flightTable);

    if (ui.button(Rectangle{area.x, area.y + area.height - FIELD_HEIGHT, 220, FIELD_HEIGHT},
                  "Remove selected flight", !flightTable.selectedId().empty())) {
        removeSelectedFlight();
    }

    Rectangle addBox = {area.x, addTop, area.width, addHeight};
    ui.panel(addBox, "Add flight");
    float labelY = addBox.y + 34;
    float rowY = addBox.y + 56;
    float x = addBox.x + 14;
    float numberWidth = 100;
    float airportWidth = (addBox.width - 28 - 120 - 3 * numberWidth - 120 - 6 * 10) / 2;

    label("Flight ID", x, labelY);
    ui.textField(Rectangle{x, rowY, 120, FIELD_HEIGHT}, newFlightId, "e.g. AL200");
    x += 130;
    Rectangle fromRect = {x, rowY, airportWidth, FIELD_HEIGHT};
    label("From", x, labelY);
    x += airportWidth + 10;
    Rectangle toRect = {x, rowY, airportWidth, FIELD_HEIGHT};
    label("To", x, labelY);
    x += airportWidth + 10;
    label("Price ($)", x, labelY);
    ui.textField(Rectangle{x, rowY, numberWidth, FIELD_HEIGHT}, newFlightPrice, "200");
    x += numberWidth + 10;
    label("Duration (min)", x, labelY);
    ui.textField(Rectangle{x, rowY, numberWidth, FIELD_HEIGHT}, newFlightDuration, "120");
    x += numberWidth + 10;
    label("Seats", x, labelY);
    bool submitted = false;
    ui.textField(Rectangle{x, rowY, numberWidth, FIELD_HEIGHT}, newFlightSeats, "100", &submitted);
    x += numberWidth + 10;
    if (ui.button(Rectangle{x, rowY, 120, FIELD_HEIGHT}, "Add flight", true, true) || submitted) {
        addFlight();
    }
    airportField(toRect, newFlightTo);
    airportField(fromRect, newFlightFrom);
}

void App::drawBenchmarkTab(Rectangle area) {
    bool running = benchmarkCountdown > 0;
    if (ui.button(Rectangle{area.x, area.y, 360, FIELD_HEIGHT},
                  running ? "Running..." : "Run benchmark (100 to 10,000 airports)", !running, true)) {
        benchmarkOutput.setText("Running... (the window pauses for a few seconds)", theme::MUTED);
        benchmarkCountdown = 2;
    }
    ui.textView(Rectangle{area.x, area.y + FIELD_HEIGHT + GAP, area.width, area.height - FIELD_HEIGHT - GAP},
                benchmarkOutput, true,
                "The benchmark builds random networks and times Dijkstra, BFS and hash-table lookups. "
                "It takes a few seconds.");
}

void App::showNewMessages() {
    Message message;
    while (takeMessage(message)) {
        Color color = theme::INFO;
        string tag = "[i]";
        if (message.level == MSG_SUCCESS) {
            color = theme::SUCCESS;
            tag = "[OK]";
        } else if (message.level == MSG_ERROR) {
            color = theme::DANGER;
            tag = "[ERROR]";
        } else if (message.level == MSG_WARNING) {
            color = theme::WARNING;
            tag = "[!]";
        }
        log.add(tag + " " + message.text, color);
        log.followBottom = true;
    }
}

void App::findBookingById() {
    string bookingId = toUpper(trim(bookingSearch.text));
    if (bookingSystem.findBooking(bookingId) == nullptr) {
        printError("No booking found with ID " + bookingId + ".");
        return;
    }
    bookingTable.selectById(bookingId);
    showBookingDetails(bookingId);
}

void App::findRoute(int routeType) {
    lastRouteType = routeType;
    currentRoute.clear();
    routeTable.setRowCount(0);
    routeSummaryTitle = "";
    canBook = false;

    string from = selectedCode(routeFrom);
    string to = selectedCode(routeTo);
    if (from.empty() || to.empty()) {
        printError("Please choose a valid airport in both the From and To fields.");
        routeSummaryText = "Choose two valid airports.";
        return;
    }
    if (from == to) {
        printError("Source and destination airports are the same.");
        routeSummaryText = "Source and destination are the same.";
        return;
    }

    bool found;
    string method;
    if (routeType == ROUTE_CHEAPEST) {
        found = graph.findCheapestRoute(from, to, currentRoute);
        method = "Cheapest:";
    } else if (routeType == ROUTE_FASTEST) {
        found = graph.findFastestRoute(from, to, currentRoute);
        method = "Fastest:";
    } else {
        found = graph.findFewestStopsRoute(from, to, currentRoute);
        method = "Fewest stops:";
    }
    if (!found) {
        printError("No route exists from " + from + " to " + to + ".");
        routeSummaryText = "No route exists from " + from + " to " + to + ".";
        return;
    }

    string path = from;
    int row = 0;
    routeTable.setRowCount(currentRoute.flights.size());
    for (ListNode<Flight*>* node = currentRoute.flights.getHead(); node != nullptr; node = node->next) {
        Flight* flight = node->data;
        path += " -> " + flight->destinationCode;
        routeTable.set(row, 0, intToString(row + 1));
        routeTable.set(row, 1, flight->flightId);
        routeTable.set(row, 2, flight->sourceCode);
        routeTable.set(row, 3, flight->destinationCode);
        routeTable.set(row, 4, formatPrice(flight->price));
        routeTable.set(row, 5, formatDuration(flight->duration));
        setSeatsCell(routeTable, row, 6, flight, true);
        routeTable.set(row, 7, intToString(flight->waitlist.size()));
        row++;
    }
    int stops = currentRoute.flights.size() - 1;
    routeSummaryTitle = method;
    routeSummaryText = path + "\nTotal price: " + formatPrice(currentRoute.totalPrice) +
                       "   |   Total flight time: " + formatDuration(currentRoute.totalDuration) +
                       "   |   Stops: " + intToString(stops);
    canBook = true;
}

void App::bookCurrentRoute(bool waitlistConfirmed) {
    if (currentRoute.flights.isEmpty()) {
        printError("Find a route first.");
        return;
    }
    string name = trim(passengerName.text);
    if (name.empty()) {
        printError("Please enter the passenger's name.");
        return;
    }
    if (containsComma(name)) {
        printError("Commas are not allowed in names.");
        return;
    }
    if (bookingSystem.isDuplicateBooking(name, currentRoute)) {
        printError(name + " already has an active booking on exactly this itinerary.");
        return;
    }

    if (!waitlistConfirmed) {
        string fullFlights;
        for (ListNode<Flight*>* node = currentRoute.flights.getHead(); node != nullptr; node = node->next) {
            if (node->data->isFull()) {
                fullFlights += " " + node->data->flightId;
            }
        }
        if (!fullFlights.empty()) {
            askConfirm(CONFIRM_WAITLIST_BOOKING, "Flight full",
                       "These flights are full:" + fullFlights + "\n\nJoin the waitlist? The passenger "
                       "keeps any free seats and is confirmed automatically when seats are released.",
                       "");
            return;
        }
    }

    Booking* booking = bookingSystem.bookRoute(name, currentRoute);
    if (booking != nullptr) {
        string bookingId = booking->bookingId;
        passengerName.clear();
        refreshAll();
        // Refresh the seat counts on the Routes tab.
        findRoute(lastRouteType);
        currentTab = TAB_BOOKINGS;
        bookingTable.selectById(bookingId);
        showBookingDetails(bookingId);
    }
}

void App::addAirport() {
    string code = toUpper(trim(newAirportCode.text));
    string name = trim(newAirportName.text);
    string city = trim(newAirportCity.text);
    string country = trim(newAirportCountry.text);

    if (!isValidAirportCode(code)) {
        printError("An airport code must be exactly 3 letters.");
        return;
    }
    if (graph.findAirport(code) != nullptr) {
        printError("Airport " + code + " already exists.");
        return;
    }
    if (name.empty() || city.empty() || country.empty()) {
        printError("Name, city and country cannot be empty.");
        return;
    }
    if (containsComma(name) || containsComma(city) || containsComma(country)) {
        printError("Commas are not allowed (they would break the CSV files).");
        return;
    }

    Airport airport;
    airport.code = code;
    airport.name = name;
    airport.city = city;
    airport.country = country;
    graph.addAirport(airport);
    printSuccess("Airport " + code + " added.");
    newAirportCode.clear();
    newAirportName.clear();
    newAirportCity.clear();
    newAirportCountry.clear();
    networkChanged();
}

void App::removeSelectedAirport() {
    string code = airportTable.selectedId();
    if (code.empty()) {
        printError("Select an airport first.");
        return;
    }
    if (graph.airportHasPassengers(code)) {
        printError("Cannot remove " + code + ": some of its flights have booked or waitlisted passengers.");
        return;
    }
    askConfirm(CONFIRM_REMOVE_AIRPORT, "Remove airport",
               "This also removes every flight to and from " + code + ". Continue?", code);
}

void App::addFlight() {
    string flightId = toUpper(trim(newFlightId.text));
    if (!isValidFlightId(flightId)) {
        printError("A flight ID must be 2-10 letters or digits.");
        return;
    }
    if (graph.findFlight(flightId) != nullptr) {
        printError("Flight " + flightId + " already exists.");
        return;
    }
    string from = selectedCode(newFlightFrom);
    string to = selectedCode(newFlightTo);
    if (from.empty() || to.empty()) {
        printError("Please choose valid From and To airports.");
        return;
    }
    if (from == to) {
        printError("Source and destination airports are the same.");
        return;
    }
    double price;
    int duration;
    int seats;
    if (!parseDouble(trim(newFlightPrice.text), price) || price < 1 || price > 100000) {
        printError("Price must be a number from 1 to 100000.");
        return;
    }
    if (!parseInt(trim(newFlightDuration.text), duration) || duration < 1 || duration > 2000) {
        printError("Duration must be a whole number of minutes from 1 to 2000.");
        return;
    }
    if (!parseInt(trim(newFlightSeats.text), seats) || seats < 1 || seats > 1000) {
        printError("Seats must be a whole number from 1 to 1000.");
        return;
    }
    if (graph.addFlight(flightId, from, to, price, duration, seats)) {
        printSuccess("Flight " + flightId + " (" + from + " -> " + to + ") added.");
        newFlightId.clear();
        networkChanged();
    } else {
        printError("Flight could not be added.");
    }
}

void App::removeSelectedFlight() {
    string flightId = flightTable.selectedId();
    Flight* flight = graph.findFlight(flightId);
    if (flight == nullptr) {
        printError("Select a flight first.");
        return;
    }
    if (graph.flightHasPassengers(flight)) {
        printError("Cannot remove " + flightId + ": it has booked or waitlisted passengers.");
        return;
    }
    graph.removeFlight(flightId);
    printSuccess("Flight " + flightId + " removed.");
    networkChanged();
}

void App::cancelSelectedBooking() {
    string bookingId = bookingTable.selectedId();
    Booking* booking = bookingSystem.findBooking(bookingId);
    if (booking == nullptr) {
        printError("Select a booking first.");
        return;
    }
    if (booking->status == STATUS_CANCELLED) {
        printError("Booking " + bookingId + " is already cancelled.");
        return;
    }
    askConfirm(CONFIRM_CANCEL_BOOKING, "Cancel booking",
               "Cancel booking " + bookingId + " for " + booking->passengerName + "?", bookingId);
}

void App::undoLastAction() {
    bookingSystem.undoLastAction();
    bookingDetails.clear();
    refreshAll();
    if (!bookingTable.selectedId().empty()) {
        showBookingDetails(bookingTable.selectedId());
    }
}

void App::saveNetwork() {
    string airportsFile = dataFolder + "/airports.csv";
    string flightsFile = dataFolder + "/flights.csv";
    if (saveAirports(airportsFile, graph) && saveFlights(flightsFile, graph)) {
        printSuccess("Network saved to " + airportsFile + " and " + flightsFile + ".");
    }
}

// Changing airports or flights makes old undo records and the last route unsafe.
void App::networkChanged() {
    currentRoute.clear();
    routeTable.setRowCount(0);
    routeSummaryTitle = "";
    routeSummaryText = "The network changed. Search again.";
    canBook = false;
    if (bookingSystem.getUndoCount() > 0) {
        bookingSystem.clearUndoHistory();
        printInfo("Undo history was cleared because the flight network changed.");
    }
    refreshAll();
}

void App::showBookingDetails(const string& bookingId) {
    Booking* booking = bookingSystem.findBooking(bookingId);
    if (booking == nullptr) {
        bookingDetails.clear();
        return;
    }

    ostringstream text;
    text << "Booking ID : " << booking->bookingId << "\n"
         << "Passenger  : " << booking->passengerName << "\n"
         << "Route      : " << booking->sourceCode << " -> " << booking->destinationCode << "\n"
         << "Status     : " << booking->status << "\n\nItinerary:\n";

    double totalPrice = 0;
    int totalDuration = 0;
    int legNumber = 1;
    for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
        Flight* flight = graph.findFlight(node->data.flightId);
        text << "  " << legNumber << ". ";
        legNumber++;
        if (flight == nullptr) {
            text << node->data.flightId << " (flight no longer exists)\n";
            continue;
        }
        totalPrice += flight->price;
        totalDuration += flight->duration;
        text << flight->flightId << "  " << flight->sourceCode << " -> " << flight->destinationCode
             << "  " << formatPrice(flight->price) << "  " << formatDuration(flight->duration) << "\n     ";
        if (booking->status == STATUS_CANCELLED) {
            text << "[Cancelled]";
        } else if (node->data.seatHeld) {
            text << "[Seat confirmed]";
        } else {
            text << "[Waitlisted - position "
                 << bookingSystem.getWaitlistPosition(flight, booking->bookingId) << "]";
        }
        text << "\n";
    }
    text << "\nTotal price      : " << formatPrice(totalPrice)
         << "\nTotal flight time: " << formatDuration(totalDuration) << "\n";
    // Add the lines one by one so the status and each leg can get its own colour.
    bookingDetails.clear();
    string all = text.str();
    size_t start = 0;
    while (start < all.size()) {
        size_t end = all.find('\n', start);
        if (end == string::npos) {
            end = all.size();
        }
        string line = all.substr(start, end - start);
        Color color = theme::TEXT;
        if (line.compare(0, 6, "Status") == 0) {
            color = statusColor(booking->status);
        } else if (line.find("[Seat confirmed]") != string::npos) {
            color = theme::SUCCESS;
        } else if (line.find("[Waitlisted") != string::npos) {
            color = theme::WARNING;
        } else if (line.find("[Cancelled]") != string::npos) {
            color = theme::DANGER;
        }
        bookingDetails.add(line, color);
        start = end + 1;
    }
}

void App::refreshAll() {
    refreshAirports();
    refreshFlights();
    refreshBookings();
    refreshWaitlists();
}

void App::refreshAirports() {
    // With search text, only airports suggested by the Trie are shown.
    string selected = airportTable.selectedId();
    string prefix = trim(airportSearch.text);
    const int MAX_RESULTS = 1000;
    string* matches = nullptr;
    int matchCount = 0;
    if (!prefix.empty()) {
        matches = new string[MAX_RESULTS];
        matchCount = graph.getSuggestions(prefix, matches, MAX_RESULTS);
    }

    airportTable.setRowCount(0);
    for (int i = 0; i < graph.getAirportCount(); i++) {
        Airport& airport = graph.getAirportAt(i);
        if (!prefix.empty()) {
            bool matched = false;
            for (int j = 0; j < matchCount; j++) {
                if (matches[j] == airport.code) {
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                continue;
            }
        }
        int row = airportTable.getRowCount();
        airportTable.setRowCount(row + 1);
        airportTable.set(row, 0, airport.code);
        airportTable.set(row, 1, airport.name);
        airportTable.set(row, 2, airport.city);
        airportTable.set(row, 3, airport.country);
        airportTable.set(row, 4, intToString(graph.countFlightsFrom(airport.code)));
    }
    delete[] matches;
    airportTable.selectById(selected);
}

void App::refreshFlights() {
    string selected = flightTable.selectedId();
    flightTable.setRowCount(0);
    for (int i = 0; i < graph.getAirportCount(); i++) {
        for (FlightNode* node = graph.getFlightsFromIndex(i); node != nullptr; node = node->next) {
            Flight* flight = node->flight;
            int row = flightTable.getRowCount();
            flightTable.setRowCount(row + 1);
            flightTable.set(row, 0, flight->flightId);
            flightTable.set(row, 1, flight->sourceCode);
            flightTable.set(row, 2, flight->destinationCode);
            flightTable.set(row, 3, formatPrice(flight->price));
            flightTable.set(row, 4, formatDuration(flight->duration));
            flightTable.set(row, 5, intToString(flight->capacity));
            setSeatsCell(flightTable, row, 6, flight, false);
            flightTable.set(row, 7, intToString(flight->waitlist.size()));
        }
    }
    flightTable.selectById(selected);
}

void App::refreshBookings() {
    string selected = bookingTable.selectedId();
    bookingTable.setRowCount(0);

    const LinkedList<Booking*>& history = bookingSystem.getBookingHistory();
    for (ListNode<Booking*>* node = history.getHead(); node != nullptr; node = node->next) {
        Booking* booking = node->data;
        double totalPrice = 0;
        for (ListNode<BookingLeg>* leg = booking->legs.getHead(); leg != nullptr; leg = leg->next) {
            Flight* flight = graph.findFlight(leg->data.flightId);
            if (flight != nullptr) {
                totalPrice += flight->price;
            }
        }
        int row = bookingTable.getRowCount();
        bookingTable.setRowCount(row + 1);
        bookingTable.set(row, 0, booking->bookingId);
        bookingTable.set(row, 1, booking->passengerName);
        bookingTable.set(row, 2, booking->sourceCode + " -> " + booking->destinationCode);
        bookingTable.set(row, 3, booking->status, statusColor(booking->status));
        bookingTable.set(row, 4, formatPrice(totalPrice));
    }
    bookingTable.selectById(selected);
}

void App::refreshWaitlists() {
    waitlistTable.setRowCount(0);
    for (int i = 0; i < graph.getAirportCount(); i++) {
        for (FlightNode* node = graph.getFlightsFromIndex(i); node != nullptr; node = node->next) {
            Flight* flight = node->flight;
            int size = flight->waitlist.size();
            if (size == 0) {
                continue;
            }
            int row = waitlistTable.getRowCount();
            waitlistTable.setRowCount(row + 1);
            waitlistTable.setRowHeader(row, true);
            waitlistTable.set(row, 0, flight->flightId + " (" + flight->sourceCode + " -> " +
                                      flight->destinationCode + ")");
            waitlistTable.set(row, 1, intToString(size) + " waiting", theme::WARNING);

            // Rotate the queue once to read it in order.
            for (int position = 1; position <= size; position++) {
                string bookingId = flight->waitlist.dequeue();
                flight->waitlist.enqueue(bookingId);
                row = waitlistTable.getRowCount();
                waitlistTable.setRowCount(row + 1);
                waitlistTable.set(row, 0, "      " + intToString(position));
                waitlistTable.set(row, 1, bookingId);
                Booking* booking = bookingSystem.findBooking(bookingId);
                if (booking != nullptr) {
                    waitlistTable.set(row, 2, booking->passengerName);
                }
            }
        }
    }
    if (waitlistTable.getRowCount() == 0) {
        waitlistTable.setRowCount(1);
        waitlistTable.set(0, 0, "All waitlists are empty.", theme::MUTED);
    }
}
