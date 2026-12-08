#include "Utils.h"
#include <sstream>
#include <iomanip>
#include "Queue.h"

using namespace std;

static Queue<Message> messageQueue;

static void addMessage(int level, const string& text) {
    Message message;
    message.level = level;
    message.text = text;
    messageQueue.enqueue(message);
}

bool takeMessage(Message& message) {
    if (messageQueue.isEmpty()) {
        return false;
    }
    message = messageQueue.dequeue();
    return true;
}

void printSuccess(const string& message) {
    addMessage(MSG_SUCCESS, message);
}

void printError(const string& message) {
    addMessage(MSG_ERROR, message);
}

void printWarning(const string& message) {
    addMessage(MSG_WARNING, message);
}

void printInfo(const string& message) {
    addMessage(MSG_INFO, message);
}

static bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

string trim(const string& text) {
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && isSpace(text[start])) {
        start++;
    }
    while (end >= start && isSpace(text[end])) {
        end--;
    }
    return text.substr(start, end - start + 1);
}

string toUpper(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.length(); i++) {
        if (result[i] >= 'a' && result[i] <= 'z') {
            result[i] = result[i] - 'a' + 'A';
        }
    }
    return result;
}

string toLower(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.length(); i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = result[i] - 'A' + 'a';
        }
    }
    return result;
}

string intToString(int number) {
    stringstream stream;
    stream << number;
    return stream.str();
}

string formatPrice(double price) {
    stringstream stream;
    stream << "$" << fixed << setprecision(2) << price;
    return stream.str();
}

string formatDuration(int minutes) {
    stringstream stream;
    stream << minutes / 60 << "h " << minutes % 60 << "m";
    return stream.str();
}

bool parseInt(const string& text, int& result) {
    if (text.empty()) {
        return false;
    }
    stringstream stream(text);
    int value;
    char extra;
    if (!(stream >> value)) {
        return false;
    }
    if (stream >> extra) {
        return false;
    }
    result = value;
    return true;
}

bool parseDouble(const string& text, double& result) {
    if (text.empty()) {
        return false;
    }
    stringstream stream(text);
    double value;
    char extra;
    if (!(stream >> value)) {
        return false;
    }
    if (stream >> extra) {
        return false;
    }
    result = value;
    return true;
}

bool isValidAirportCode(const string& code) {
    if (code.length() != 3) {
        return false;
    }
    for (size_t i = 0; i < code.length(); i++) {
        if (code[i] < 'A' || code[i] > 'Z') {
            return false;
        }
    }
    return true;
}

bool isValidFlightId(const string& flightId) {
    if (flightId.length() < 2 || flightId.length() > 10) {
        return false;
    }
    for (size_t i = 0; i < flightId.length(); i++) {
        char c = flightId[i];
        bool isLetter = (c >= 'A' && c <= 'Z');
        bool isDigit = (c >= '0' && c <= '9');
        if (!isLetter && !isDigit) {
            return false;
        }
    }
    return true;
}

bool containsComma(const string& text) {
    return text.find(',') != string::npos;
}
