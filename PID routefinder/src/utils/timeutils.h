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

int GTFSTimeToSecFast(const std::string& s);


#endif