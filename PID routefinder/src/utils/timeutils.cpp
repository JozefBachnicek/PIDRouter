#include "utils/timeutils.h"
#include <format>

std::string removeQuotes(std::string& original) {
    //From "Content" returns Content

    if (original.size() >= 2 && original.front() == '"' && original.back() == '"') {
        return original.substr(1, original.size() - 2);
    }

    return original; // No complete quotation to remove
}

int GTFSTimeToSecFast(const std::string& s) {
    //Expected format: "HH:MM:SS" (potentially with quotes)
    const char* ptr = s.data();

    //Skip quotes if present
    if (*ptr == '"') ptr++;

    int h = 0, m = 0, sec = 0;

    //Parse Hours
    while (*ptr >= '0' && *ptr <= '9') {
        h = h * 10 + (*ptr - '0');
        ptr++;
    }
    if (*ptr == ':') ptr++;

    //Parse Minutes
    while (*ptr >= '0' && *ptr <= '9') {
        m = m * 10 + (*ptr - '0');
        ptr++;
    }
    if (*ptr == ':') ptr++;

    //Parse Seconds
    while (*ptr >= '0' && *ptr <= '9') {
        sec = sec * 10 + (*ptr - '0');
        ptr++;
    }

    return h * 3600 + m * 60 + sec;
}

std::string intToHumanTime(int seconds){
    //Locallly we store time in seconds, recalculate it to hours (mod 24)
    
    int h = (seconds / 3600) % 24; //GTFS time can be above 24:00:00
    int m = (seconds / 60) % 60;
    int s = seconds % 60;

    return std::format("{:02}:{:02}:{:02}", h, m, s);
}