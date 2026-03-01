#ifndef TIMEUTILS_H
#define TIMEUTILS_H

#include <string>
#include <algorithm>
#include <cctype>

std::string removeQuotes(std::string& original) {
	//From "Content" returns Content

	if (original.size() >= 2 && original.front() == '"' && original.back() == '"') {
		return original.substr(1, original.size() - 2);
	}

	return original; // No complete quotation to remove
}

int GTFSTimeToSec(std::string & timeString) {
	//Recieves a GTFS string with quotes, returns
	//Time in seconds since service stars (so handles 25:45:00)

	std::string s = removeQuotes(timeString);

	size_t p1 = s.find(':');
	if (p1 == std::string::npos) return -1;
	size_t p2 = s.find(':', p1 + 1);
	if (p2 == std::string::npos) return -1;

	std::string hours = s.substr(0, p1);
	std::string minutes = s.substr(p1 + 1, p2 - p1 - 1);
	std::string seconds = s.substr(p2 + 1);

	if (hours.empty() || minutes.empty() || seconds.empty()) return -1;

	try {
		int h = std::stoi(hours);
		int m = std::stoi(minutes);
		int sec = std::stoi(seconds);

		if (m < 0 || m > 59) return -1;
		if (sec < 0 || sec > 59) return -1;
		if (h < 0) return -1;

		return h * 3600 + m * 60 + sec;
	}
	catch (...) {
		return -1; 
	}
}


#endif