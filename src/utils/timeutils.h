#ifndef TIMEUTILS_H
#define TIMEUTILS_H

#include <string>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <format>
#include <string_view>

/* Changes GTFS time (string HH:MM:SS) into seconds. 
Expected input format: "HH:MM:SS" (potentially with quotes)*/
inline int GTFSTimeToSecFast(const std::string_view s) {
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

//Converts time in int seconds to HH:MM:SS format (HH < 24)
//Input - time in seconds
inline std::string intToHumanTime(int seconds) {

    int h = (seconds / 3600) % 24; //GTFS time can be above 24:00:00, humans dont like that
    int m = (seconds / 60) % 60;
    int s = seconds % 60;

    return std::format("{:02}:{:02}:{:02}", h, m, s);
}

//Returns hours, munutes, seconds, doesnt modulo hours
inline std::tuple<int, int, int> intToNumbers(int seconds){
    int h = (seconds / 3600);  
    int m = (seconds / 60) % 60;
    int s = seconds % 60;

    return std::make_tuple(h, m, s);
}

//Sakamoto's algorithm for finding day from a year
inline int getDayOfWeek(int yyyymmdd) {
    int y = yyyymmdd / 10000;
    int m = (yyyymmdd / 100) % 100;
    int d = yyyymmdd % 100;

    static constexpr int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    y -= m < 3;

    // returns 0 to 6 (sunday is 0) 
    int dow = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;

    // Shift it so 0=Monday, 7=Sunday 
    return (dow + 6) % 7;
}

//Takes YYYYMMDD date, returns YYYYMMDD date of the day before.
inline int getYesterdayDate(int today) {
    //Generate yesterdays date
    int y = today / 10000;
    int m = (today / 100) % 100;
    int d = today % 100;

    std::tm date_tm = {};
    date_tm.tm_year = y - 1900;
    date_tm.tm_mon = m - 1;
    date_tm.tm_mday = d - 1; //Shift back one day
    date_tm.tm_isdst = -1;
    std::mktime(&date_tm);

    int depDateYest = (date_tm.tm_year + 1900) * 10000 + (date_tm.tm_mon + 1) * 100 + date_tm.tm_mday;
    return depDateYest;
}

#endif