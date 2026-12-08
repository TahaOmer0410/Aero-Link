#ifndef BOOKINGSYSTEM_H
#define BOOKINGSYSTEM_H

#include <string>
#include "Booking.h"
#include "Graph.h"
#include "HashTable.h"
#include "LinkedList.h"
#include "Stack.h"

const std::string ACTION_BOOK = "BOOK";
const std::string ACTION_CANCEL = "CANCEL";

// A booking's place in a flight's waitlist (0 = front).
struct WaitlistRecord {
    std::string bookingId;
    std::string flightId;
    int position;
};

// Data needed to undo one booking or cancellation.
// promotions lists who got the released seats, so undo can put them back in line.
struct UndoAction {
    std::string type;
    std::string bookingId;
    LinkedList<WaitlistRecord> waitlistRemovals;
    LinkedList<WaitlistRecord> promotions;
};

class BookingSystem {
private:
    Graph& graph;
    HashTable<Booking*> bookingTable;
    LinkedList<Booking*> bookingHistory;
    Stack<UndoAction*> undoStack;
    int nextBookingNumber;

    std::string generateBookingId();
    BookingLeg* findLeg(Booking* booking, const std::string& flightId);
    bool allLegsHaveSeats(Booking* booking);
    bool hasSameFlights(Booking* booking, const Route& route);

    bool promoteFromWaitlist(Flight* flight, UndoAction* action);
    int removeFromWaitlist(Flight* flight, const std::string& bookingId);
    void insertIntoWaitlist(Flight* flight, const std::string& bookingId, int position);

    void undoBooking(UndoAction* action);
    void undoCancellation(UndoAction* action);

public:
    BookingSystem(Graph& networkGraph);
    ~BookingSystem();

    bool isDuplicateBooking(const std::string& passengerName, const Route& route);
    Booking* bookRoute(const std::string& passengerName, const Route& route);
    bool cancelBooking(const std::string& bookingId);
    Booking* findBooking(const std::string& bookingId);

    // Waitlist position is 1-based; 0 means not waiting.
    int getWaitlistPosition(Flight* flight, const std::string& bookingId);
    const LinkedList<Booking*>& getBookingHistory() const;
    int getUndoCount() const;

    bool undoLastAction();
    void clearUndoHistory();

};

#endif
