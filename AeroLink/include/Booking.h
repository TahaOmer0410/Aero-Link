#ifndef BOOKING_H
#define BOOKING_H

#include <string>
#include "LinkedList.h"

const std::string STATUS_CONFIRMED = "CONFIRMED";
const std::string STATUS_WAITLISTED = "WAITLISTED";
const std::string STATUS_CANCELLED = "CANCELLED";

// seatHeld is false while the passenger is on this flight's waitlist.
struct BookingLeg {
    std::string flightId;
    bool seatHeld;
};

// CONFIRMED only when every leg has a seat; otherwise WAITLISTED.
struct Booking {
    std::string bookingId;
    std::string passengerName;
    std::string sourceCode;
    std::string destinationCode;
    std::string status;
    LinkedList<BookingLeg> legs;
};

#endif
