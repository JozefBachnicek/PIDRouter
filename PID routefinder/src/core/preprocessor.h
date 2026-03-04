#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <fstream>

#include<unordered_map>
#include<map>

#include <string>
#include <vector>
#include <iostream>

struct connection
{
	int departureStopID;
	int arrivalStopID;
	int departureTime;
	int arrivalTime;
};

struct stop {
    int internalID = -1;
    int nodeID = -1;

    float lat = 0.0f;
    float lon = 0.0f;

    std::string commonName;

    std::vector<std::string> platformGTFSIDs;
};

class StopManager {

public:
	
	void loadStops(std::ifstream& stopFile);

	int getInternalID(std::string gtfsID);

	void getStop(int internalID);

	void printStop(const stop & s);

	std::vector<stop> search(std::string searchstring);

	std::vector<stop> stopsVector;
	std::map<int, int> nodeIdToInternalId;
	std::unordered_map<std::string, int> gtfsToInternal;

private:
	void updateStop(int node, float lat, float lon, std::string gtfsID);
};

class ConnectionManager {
public:
	void loadStops(std::ifstream& connectionStream);

	std::vector<connection> connectionVector;
};

#endif // !PREPROCESSOR_H
