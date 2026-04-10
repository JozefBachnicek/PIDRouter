#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <fstream>
#include <filesystem>
#include<unordered_map>
#include<map>

#include <string>
#include <string_view>
#include <vector>
#include <iostream>

#include "utils/parserUtils.h"
#include "utils/timeutils.h"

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
    //Identification
	int internalID = -1;  //Int id of the stop
	std::string gtfsID;  //gftsID from stops.txt
	int nodeID = -1;	//asw nodeID, aka "large stop"
	int platformID = -1;  //asw platform ID, aka "the exact platform"
	
	//Metadata / for UI
	std::string commonName;
	std::string normalizedName;
	std::string platformCode;
	int locationType = 0;

	//Flags about stop
	bool isPassenger = false;
	bool wheelchair = false;

	//Localisation
    float lat = 0.0f;
    float lon = 0.0f;
	std::string zoneID = "";
	
	//May be useful in future, currently not managed
	int parentStationID = -1; //The GTFS id of parent station
	int levelID = -1;         //Floor index
};


class StopManager {

public:

	void loadStops(std::ifstream& stopFile);

	int getInternalID(std::string gtfsID);


	void printStop(const stop & s);

	std::vector<stop> stopsVector;
	std::map<int, int> nodeIdToInternalId;
	std::unordered_map<std::string, int> gtfsToInternal;

	std::vector<std::vector<int>> nodeToPlatforms;

private:
	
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
