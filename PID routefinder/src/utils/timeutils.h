#ifndef TIMEUTILS_H
#define TIMEUTILS_H

#include <string>
#include <algorithm>
#include <cctype>

std::string removeQuotes(std::string& original);

int GTFSTimeToSecFast(const std::string& s);

std::string intToHumanTime(int seconds);

int getDayOfWeek(int yyyymmdd);

int getYesterdayDate(int today);

#endif