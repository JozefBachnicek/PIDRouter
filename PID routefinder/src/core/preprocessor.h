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
#include "utils/stringUtils.h"

#pragma pack(push, 1)

//Has to be plain type to enable saving to binary!!!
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

struct serviceCalendar {
	std::string serviceGtfsId;
	int internalServiceID = -1;

	bool days[7] = { false }; //Monday - Sunday

	//In YYYYMMDD
	int startDate = 0;
	int endDate = 0;
};

struct serviceException {
	std::string serviceGTFS;

	int exceptionDate = 0; //In YYYYMMDD

	// 0 - undefined
	// 1 - add service at the given day
	// 2 - remove service at given day
	int exceptionType = 0;  
};

struct Trip {
	std::string tripGtfs;
	int internalID = -1;
	
	int routeId = -1;
	int serviceId = -1;
	std::string headsign;


	//Other stuff (accessibility, bikes...) can be added later
};

struct route {
	std::string routeGtfsID;
	int internalID = -1;
	std::string routeShortName;
	int routeType = 2;

	std::string routeColor;
	//Rest can be added later (full names, coloring stuff)...
};

class StopManager {

public:

	int loadStops(const std::filesystem::path & stopFile);

	int getInternalID(std::string gtfsID);


	void printStop(const stop & s);

	bool isValidInternalID(int id) const;

	// Filter stops by a user search string. Puts matching internalIDs into targetList.
	// Keeps at most 20 results and deduplicates by commonName.
	// This returns internal IDs to avoid dangling pointers if stopsVector is modified.
	void filterStops(std::string_view buffer, std::vector<int>& targetList) const;


	std::vector<stop> stopsVector;
	std::map<int, int> nodeIdToInternalId;
	std::unordered_map<std::string, int> gtfsToInternal;

	std::vector<std::vector<int>> nodeToPlatforms;

private:
	
};

class ConnectionManager {
public:
	int loadRoutes(const std::filesystem::path& routeFilePath);
	int loadCalendar(const std::filesystem::path & calendarFilePath);
	int loadCalendarDates(const std::filesystem::path& calendarDateFilePath);
	int loadTrips(const std::filesystem::path& tripsFilePath);

	int loadConnections(const std::filesystem::path& connectionsFile, StopManager& sm);

	bool loadConnectionsBinary(const std::filesystem::path& binPath);
	bool saveConnectionsBinary(const std::filesystem::path& binPath) const;

	void printConnection(connection con);

	std::vector<route> routeVector;
	std::unordered_map<std::string, int> routegtfsToInternal;

	std::vector<serviceCalendar> calendarVector;
	std::unordered_map<std::string, int> calendarGtfsToInternal;
	// Outer index = internalServiceID
	std::vector<std::vector<serviceException>> calendarExceptions;

	std::vector<Trip> tripsVector;
	std::unordered_map<std::string, int> tripGtfsToInternal;

	std::vector<connection> connectionsVector;

};

#endif // !PREPROCESSOR_H
