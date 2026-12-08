#ifndef FLIGHT_H
#define FLIGHT_H

#include <string>
#include "Queue.h"

// Directed weighted edge. waitlist holds booking IDs in FIFO order.
struct Flight {
    std::string flightId;
    std::string sourceCode;
    std::string destinationCode;
    double price;
    int duration;          // minutes
    int capacity;
    int availableSeats;
    Queue<std::string> waitlist;

    Flight(const std::string& id, const std::string& source, const std::string& destination,
           double ticketPrice, int durationMinutes, int seatCapacity)
        : flightId(id), sourceCode(source), destinationCode(destination),
          price(ticketPrice), duration(durationMinutes),
          capacity(seatCapacity), availableSeats(seatCapacity) {}

    bool isFull() const {
        return availableSeats <= 0;
    }
};

#endif
