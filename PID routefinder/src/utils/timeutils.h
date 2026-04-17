#ifndef TIMEUTILS_H
#define TIMEUTILS_H

#include <string>
#include <algorithm>
#include <cctype>



int GTFSTimeToSecFast(const std::string& s);

std::string intToHumanTime(int seconds);

int getDayOfWeek(int yyyymmdd);

int getYesterdayDate(int today);

#endif