#ifndef UTILS_H
#define UTILS_H

#include <string>

const int MSG_SUCCESS = 0;
const int MSG_ERROR   = 1;
const int MSG_WARNING = 2;
const int MSG_INFO    = 3;

struct Message {
    int level;
    std::string text;
};

// print* functions add a Message to a queue; the GUI takes them out to show in its log.
bool takeMessage(Message& message);

void printSuccess(const std::string& message);
void printError(const std::string& message);
void printWarning(const std::string& message);
void printInfo(const std::string& message);

std::string trim(const std::string& text);
std::string toUpper(const std::string& text);
std::string toLower(const std::string& text);
std::string intToString(int number);
std::string formatPrice(double price);
std::string formatDuration(int minutes);

bool parseInt(const std::string& text, int& result);
bool parseDouble(const std::string& text, double& result);
bool isValidAirportCode(const std::string& code);
bool isValidFlightId(const std::string& flightId);
bool containsComma(const std::string& text);

#endif
