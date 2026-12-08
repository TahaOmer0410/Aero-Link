#include "BookingSystem.h"
#include "Utils.h"

using namespace std;

BookingSystem::BookingSystem(Graph& networkGraph)
    : graph(networkGraph), bookingTable(101), nextBookingNumber(1001) {}

BookingSystem::~BookingSystem() {
    clearUndoHistory();
    for (ListNode<Booking*>* node = bookingHistory.getHead(); node != nullptr; node = node->next) {
        delete node->data;
    }
}

string BookingSystem::generateBookingId() {
    string id = "BK" + intToString(nextBookingNumber);
    nextBookingNumber++;
    return id;
}

BookingLeg* BookingSystem::findLeg(Booking* booking, const string& flightId) {
    for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
        if (node->data.flightId == flightId) {
            return &node->data;
        }
    }
    return nullptr;
}

bool BookingSystem::allLegsHaveSeats(Booking* booking) {
    for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
        if (!node->data.seatHeld) {
            return false;
        }
    }
    return true;
}

bool BookingSystem::hasSameFlights(Booking* booking, const Route& route) {
    if (booking->legs.size() != route.flights.size()) {
        return false;
    }
    ListNode<BookingLeg>* legNode = booking->legs.getHead();
    ListNode<Flight*>* flightNode = route.flights.getHead();
    while (legNode != nullptr) {
        if (legNode->data.flightId != flightNode->data->flightId) {
            return false;
        }
        legNode = legNode->next;
        flightNode = flightNode->next;
    }
    return true;
}

Booking* BookingSystem::findBooking(const string& bookingId) {
    Booking* booking;
    if (bookingTable.search(bookingId, booking)) {
        return booking;
    }
    return nullptr;
}

// Queue only has enqueue/dequeue, so we inspect or edit the middle by rotating it once.
int BookingSystem::removeFromWaitlist(Flight* flight, const string& bookingId) {
    int position = -1;
    int size = flight->waitlist.size();
    for (int i = 0; i < size; i++) {
        string current = flight->waitlist.dequeue();
        if (current == bookingId && position == -1) {
            position = i;
        } else {
            flight->waitlist.enqueue(current);
        }
    }
    return position;
}

void BookingSystem::insertIntoWaitlist(Flight* flight, const string& bookingId, int position) {
    int size = flight->waitlist.size();
    if (position < 0 || position > size) {
        position = size;
    }
    for (int i = 0; i < size; i++) {
        if (i == position) {
            flight->waitlist.enqueue(bookingId);
        }
        flight->waitlist.enqueue(flight->waitlist.dequeue());
    }
    if (position == size) {
        flight->waitlist.enqueue(bookingId);
    }
}

int BookingSystem::getWaitlistPosition(Flight* flight, const string& bookingId) {
    int position = 0;
    int size = flight->waitlist.size();
    for (int i = 0; i < size; i++) {
        string current = flight->waitlist.dequeue();
        if (current == bookingId && position == 0) {
            position = i + 1;
        }
        flight->waitlist.enqueue(current);
    }
    return position;
}

// Gives a released seat to the first waitlisted passenger and records it for undo.
bool BookingSystem::promoteFromWaitlist(Flight* flight, UndoAction* action) {
    if (flight->waitlist.isEmpty() || flight->availableSeats <= 0) {
        return false;
    }

    string bookingId = flight->waitlist.dequeue();
    Booking* booking = findBooking(bookingId);
    if (booking == nullptr) {
        return false;
    }
    BookingLeg* leg = findLeg(booking, flight->flightId);
    if (leg == nullptr) {
        return false;
    }

    leg->seatHeld = true;
    flight->availableSeats--;

    if (action != nullptr) {
        WaitlistRecord record;
        record.bookingId = bookingId;
        record.flightId = flight->flightId;
        record.position = 0;
        action->promotions.insertAtEnd(record);
    }

    if (allLegsHaveSeats(booking)) {
        booking->status = STATUS_CONFIRMED;
        printSuccess("Waitlist promotion: " + booking->passengerName + " (" + bookingId +
                     ") got a seat on " + flight->flightId + ". Booking is now CONFIRMED.");
    } else {
        printInfo("Waitlist promotion: " + booking->passengerName + " (" + bookingId +
                  ") got a seat on " + flight->flightId + " but is still waiting for other flights.");
    }
    return true;
}

bool BookingSystem::isDuplicateBooking(const string& passengerName, const Route& route) {
    for (ListNode<Booking*>* node = bookingHistory.getHead(); node != nullptr; node = node->next) {
        Booking* booking = node->data;
        if (booking->status != STATUS_CANCELLED &&
            toLower(booking->passengerName) == toLower(passengerName) &&
            hasSameFlights(booking, route)) {
            return true;
        }
    }
    return false;
}

// Takes a seat on every flight that has one and joins the waitlist of every full one.
Booking* BookingSystem::bookRoute(const string& passengerName, const Route& route) {
    if (route.flights.isEmpty()) {
        return nullptr;
    }

    Booking* booking = new Booking();
    booking->bookingId = generateBookingId();
    booking->passengerName = passengerName;
    booking->sourceCode = route.flights.getHead()->data->sourceCode;
    booking->destinationCode = route.flights.getTail()->data->destinationCode;

    bool allSeatsReserved = true;
    for (ListNode<Flight*>* node = route.flights.getHead(); node != nullptr; node = node->next) {
        Flight* flight = node->data;
        BookingLeg leg;
        leg.flightId = flight->flightId;
        if (flight->availableSeats > 0) {
            flight->availableSeats--;
            leg.seatHeld = true;
        } else {
            flight->waitlist.enqueue(booking->bookingId);
            leg.seatHeld = false;
            allSeatsReserved = false;
        }
        booking->legs.insertAtEnd(leg);
    }

    if (allSeatsReserved) {
        booking->status = STATUS_CONFIRMED;
    } else {
        booking->status = STATUS_WAITLISTED;
    }

    bookingTable.insert(booking->bookingId, booking);
    bookingHistory.insertAtEnd(booking);

    UndoAction* action = new UndoAction();
    action->type = ACTION_BOOK;
    action->bookingId = booking->bookingId;
    undoStack.push(action);

    if (allSeatsReserved) {
        printSuccess("Booking confirmed! Booking ID: " + booking->bookingId);
    } else {
        printWarning("Booking " + booking->bookingId + " has been placed on the WAITLIST.");
        for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
            Flight* flight = graph.findFlight(node->data.flightId);
            if (node->data.seatHeld) {
                printInfo("Seat reserved on " + flight->flightId + ".");
            } else {
                int position = getWaitlistPosition(flight, booking->bookingId);
                printWarning("Waitlisted on " + flight->flightId + " (position " + intToString(position) + ").");
            }
        }
        printInfo("You will be confirmed automatically when seats become available.");
    }
    return booking;
}

bool BookingSystem::cancelBooking(const string& bookingId) {
    Booking* booking = findBooking(bookingId);
    if (booking == nullptr) {
        printError("No booking found with ID " + bookingId + ".");
        return false;
    }
    if (booking->status == STATUS_CANCELLED) {
        printError("Booking " + bookingId + " is already cancelled.");
        return false;
    }

    UndoAction* action = new UndoAction();
    action->type = ACTION_CANCEL;
    action->bookingId = bookingId;

    booking->status = STATUS_CANCELLED;
    printSuccess("Booking " + bookingId + " for " + booking->passengerName + " has been cancelled.");

    // seatHeld is left unchanged so that undo knows which seats to take back.
    for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
        Flight* flight = graph.findFlight(node->data.flightId);
        if (flight == nullptr) {
            continue;
        }
        if (node->data.seatHeld) {
            flight->availableSeats++;
            printInfo("Seat released on " + flight->flightId + ".");
            promoteFromWaitlist(flight, action);
        } else {
            int position = removeFromWaitlist(flight, bookingId);
            if (position != -1) {
                WaitlistRecord record;
                record.bookingId = bookingId;
                record.flightId = flight->flightId;
                record.position = position;
                action->waitlistRemovals.insertAtEnd(record);
                printInfo("Removed from the waitlist of " + flight->flightId + ".");
            }
        }
    }

    undoStack.push(action);
    return true;
}

bool BookingSystem::undoLastAction() {
    if (undoStack.isEmpty()) {
        printWarning("Nothing to undo.");
        return false;
    }
    UndoAction* action = undoStack.pop();
    if (action->type == ACTION_BOOK) {
        undoBooking(action);
    } else {
        undoCancellation(action);
    }
    delete action;
    return true;
}

// Frees the booking's seats, removes it from waitlists and deletes it.
void BookingSystem::undoBooking(UndoAction* action) {
    Booking* booking = findBooking(action->bookingId);
    if (booking == nullptr) {
        printError("Booking " + action->bookingId + " no longer exists.");
        return;
    }

    for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
        Flight* flight = graph.findFlight(node->data.flightId);
        if (flight == nullptr) {
            continue;
        }
        if (node->data.seatHeld) {
            flight->availableSeats++;
            promoteFromWaitlist(flight, nullptr);
        } else {
            removeFromWaitlist(flight, booking->bookingId);
        }
    }

    printSuccess("Undo: booking " + booking->bookingId + " for " + booking->passengerName +
                 " has been removed and its seats restored.");
    bookingTable.remove(booking->bookingId);
    bookingHistory.remove(booking);
    delete booking;
}

// Promoted passengers return to the front of their waitlists first,
// then the booking regains its original seats and waitlist positions.
void BookingSystem::undoCancellation(UndoAction* action) {
    Booking* booking = findBooking(action->bookingId);
    if (booking == nullptr) {
        printError("Booking " + action->bookingId + " no longer exists.");
        return;
    }

    for (ListNode<WaitlistRecord>* node = action->promotions.getHead(); node != nullptr; node = node->next) {
        Booking* promoted = findBooking(node->data.bookingId);
        Flight* flight = graph.findFlight(node->data.flightId);
        if (promoted == nullptr || flight == nullptr) {
            continue;
        }
        BookingLeg* leg = findLeg(promoted, flight->flightId);
        if (leg == nullptr) {
            continue;
        }
        leg->seatHeld = false;
        flight->availableSeats++;
        promoted->status = STATUS_WAITLISTED;
        insertIntoWaitlist(flight, promoted->bookingId, 0);
        printInfo(promoted->passengerName + " (" + promoted->bookingId +
                  ") goes back to the front of the waitlist for " + flight->flightId + ".");
    }

    for (ListNode<BookingLeg>* node = booking->legs.getHead(); node != nullptr; node = node->next) {
        if (!node->data.seatHeld) {
            continue;
        }
        Flight* flight = graph.findFlight(node->data.flightId);
        if (flight == nullptr) {
            continue;
        }
        if (flight->availableSeats > 0) {
            flight->availableSeats--;
        } else {
            // Should not happen, but if the seat is gone the passenger waits instead.
            node->data.seatHeld = false;
            flight->waitlist.enqueue(booking->bookingId);
        }
    }

    for (ListNode<WaitlistRecord>* node = action->waitlistRemovals.getHead(); node != nullptr; node = node->next) {
        Flight* flight = graph.findFlight(node->data.flightId);
        if (flight != nullptr) {
            insertIntoWaitlist(flight, booking->bookingId, node->data.position);
        }
    }

    if (allLegsHaveSeats(booking)) {
        booking->status = STATUS_CONFIRMED;
    } else {
        booking->status = STATUS_WAITLISTED;
    }
    printSuccess("Undo: cancellation of " + booking->bookingId + " reversed. Status is " +
                 booking->status + " again.");
}

const LinkedList<Booking*>& BookingSystem::getBookingHistory() const {
    return bookingHistory;
}

int BookingSystem::getUndoCount() const {
    return undoStack.size();
}

void BookingSystem::clearUndoHistory() {
    while (!undoStack.isEmpty()) {
        delete undoStack.pop();
    }
}
