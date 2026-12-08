#ifndef APP_H
#define APP_H

#include <string>

#include "Ui.h"
#include "Graph.h"
#include "BookingSystem.h"

const int MAX_SUGGESTIONS = 10;

// Text box for an airport. Suggestions come from our Trie (Graph::getSuggestions).
struct AirportField {
    TextBuffer buffer;
    std::string labels[MAX_SUGGESTIONS];
    int suggestionCount;
    int highlighted;
    bool open;

    AirportField() : suggestionCount(0), highlighted(-1), open(false) {}
};

// The main window. It only shows things and reacts to clicks;
// the real work is done by Graph and BookingSystem.
class App {
public:
    App(Graph& graph, BookingSystem& bookingSystem, const std::string& dataFolder);
    ~App();

    void run();

private:
    enum Tab { TAB_ROUTES, TAB_BOOKINGS, TAB_WAITLISTS, TAB_AIRPORTS, TAB_FLIGHTS, TAB_BENCHMARK, TAB_COUNT };
    enum ConfirmAction { CONFIRM_NONE, CONFIRM_WAITLIST_BOOKING, CONFIRM_REMOVE_AIRPORT, CONFIRM_CANCEL_BOOKING };

    Graph& graph;
    BookingSystem& bookingSystem;
    std::string dataFolder;
    Ui ui;

    int currentTab;
    Route currentRoute;      // last route found on the Routes tab
    int lastRouteType;       // which search produced it

    // Yes/No dialog. confirmAction says what to do if the user clicks Yes.
    int confirmAction;
    std::string confirmTitle;
    std::string confirmMessage;
    std::string confirmTarget;

    // Autocomplete list of the airport box being typed in. Drawn last so it is on top.
    AirportField* openDropdown;
    Rectangle dropdownRect;

    LineBuffer log;

    // Routes tab
    AirportField routeFrom;
    AirportField routeTo;
    std::string routeSummaryTitle;
    std::string routeSummaryText;
    TableData routeTable;
    TextBuffer passengerName;
    bool canBook;

    // Airports tab
    TextBuffer airportSearch;
    TableData airportTable;
    TextBuffer newAirportCode;
    TextBuffer newAirportName;
    TextBuffer newAirportCity;
    TextBuffer newAirportCountry;

    // Flights tab
    TableData flightTable;
    TextBuffer newFlightId;
    AirportField newFlightFrom;
    AirportField newFlightTo;
    TextBuffer newFlightPrice;
    TextBuffer newFlightDuration;
    TextBuffer newFlightSeats;

    // Bookings tab
    TextBuffer bookingSearch;
    TableData bookingTable;
    LineBuffer bookingDetails;

    // Waitlists tab
    TableData waitlistTable;

    // Benchmark tab
    LineBuffer benchmarkOutput;
    int benchmarkCountdown;  // wait a couple of frames so "Running..." is drawn before the window freezes

    void frame();
    void drawHeader(float width);
    void drawTabs(float width);
    void drawLog(Rectangle area);
    void drawStatusBar(float width, float height);
    void drawConfirmDialog(float width, float height);
    void drawDropdown();
    void handleShortcuts();

    void drawRoutesTab(Rectangle area);
    void drawBookingsTab(Rectangle area);
    void drawWaitlistsTab(Rectangle area);
    void drawAirportsTab(Rectangle area);
    void drawFlightsTab(Rectangle area);
    void drawBenchmarkTab(Rectangle area);

    void airportField(Rectangle area, AirportField& field);
    void updateSuggestions(AirportField& field);
    std::string selectedCode(const AirportField& field);
    void label(const std::string& text, float x, float y);

    void askConfirm(int action, const std::string& title, const std::string& message,
                    const std::string& target);
    void confirmAccepted();

    void showNewMessages();
    void findRoute(int routeType);
    void bookCurrentRoute(bool waitlistConfirmed);
    void findBookingById();
    void addAirport();
    void removeSelectedAirport();
    void addFlight();
    void removeSelectedFlight();
    void cancelSelectedBooking();
    void undoLastAction();
    void saveNetwork();
    void showBookingDetails(const std::string& bookingId);
    void networkChanged();

    void refreshAll();
    void refreshAirports();
    void refreshFlights();
    void refreshBookings();
    void refreshWaitlists();
};

#endif
