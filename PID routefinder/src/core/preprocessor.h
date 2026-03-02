#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <fstream>

#include<unordered_map>

#include <string>
#include <vector>

struct connection
{
	int departureStopID;
	int arrivalStopID;
	int departureTime;
	int arrivalTime;
};

struct stop {
	int internalID;
	int aswNodeID;
	std::vector<int> PlatformIDs;

	std::string commonName;
	std::string internalName;
	
	double latitude;
	double longitude;
};

class StopManager {

public:
	
	void loadStops(std::ifstream& stopFile);

	void getInternalID(std::string gtfsID);

	void getStop(int internalID);

	std::vector<stop> search(std::string searchstring);

	std::vector<stop> stops;
	std::unordered_map<std::string, int> platIdToInternalID;

private:
	int parseAswNode(std::string stopId) {
		// Logic to strip 'U' and 'Z...' to get the middle number
		// Example: "U279Z1" -> 279
		return std::stoi(stopId.substr(1, stopId.find_first_of("ZV") - 1));
	}

	int parseAswPlatform(std::string stopId) {
		// Example cases: "U279Z101P", "U279Z101", "U279"
		size_t zPos = stopId.find_first_of("ZV");

		if (zPos != std::string::npos && zPos + 1 < stopId.length()) {
			std::string platformPart = stopId.substr(zPos + 1);

			// Remove trailing 'P' or other non-digit characters
			// We look for the first character that isn't a number
			size_t lastDigit = platformPart.find_first_not_of("0123456789");

			if (lastDigit != std::string::npos) {
				platformPart = platformPart.substr(0, lastDigit);
			}

			// Final check: is the string empty after stripping?
			if (!platformPart.empty()) {
				return std::stoi(platformPart);
			}
		}
		return 0; // Default if no platform info exists
	}

};

#endif // !PREPROCESSOR_H
