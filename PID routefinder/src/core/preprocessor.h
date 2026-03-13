#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <fstream>
#include <filesystem>
#include<unordered_map>
#include<map>

#include <string>
#include <vector>
#include <iostream>

#pragma pack(push, 1)
struct connection
{
	int departureStopID;
	int arrivalStopID;
	int departureTime;
	int arrivalTime;

	int tripID;
};
#pragma pack(pop)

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
	void loadConnections(std::ifstream& connectionStream, StopManager & sm);

	void printConnection(connection con);
	
	void saveBinary(const std::filesystem::path &dataPath);
	void loadBinary(const std::filesystem::path &dataPath);

	//Saves the mapping from 
	void saveTripsMapping(const std::filesystem::path& dataPath);
	void loadTripsMapping(const std::filesystem::path& dataPath);

	std::vector<connection> connectionsVector;
	std::vector<std::string> tripInternalToName;

	
};

#endif // !PREPROCESSOR_H
