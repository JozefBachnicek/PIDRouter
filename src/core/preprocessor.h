#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <fstream>
#include <filesystem>
#include<unordered_map>
#include<unordered_set>
#include<map>

#include <string>
#include <string_view>
#include <vector>
#include <iostream>

#include "utils/parserUtils.h"
#include "utils/timeutils.h"
#include "utils/stringUtils.h"

//Why pragma? To ensure no padding is added for cpu optimisation while saving for binary
//This ensures that is always takes 20 bytes (in current version) no matter the environment.
#pragma pack(push, 1)

//Predefined values are for Prague.
struct GTFSSizes {
	// Rough upper bounds sizes for vector reservations
	size_t expectedStops = 20000;
	size_t expectedTrips = 90000;
	size_t expectedConnections = 1600000;

	// Safety bounds for binary loading (real number is ~1,6 million)
	size_t minSafeConnections = 100000;
	size_t maxSafeConnections = 10000000;
};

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

	StopManager(const GTFSSizes & s = GTFSSizes()) : vectorSizes(s) {}

	/// <summary>
	/// Loads stops into the manager from stops.txt file, which is in GTFS (prague) format.
	/// </summary>
	/// <param name="stopFile">Filepath to where stops.txt is located.</param>
	/// <returns>true if successful, false otherwise</returns>
	bool loadStops(const std::filesystem::path & stopFile);
	
	/// <summary>
	/// Finds internal id for given GTFS name string
	/// </summary>
	/// <param name="gtfsID"> - reference to a string with GTFSname</param>
	/// <returns>internalG id for the given stop, -1 if not found</returns>
	int getInternalID(const std::string & gtfsID);

	//Old debug print for printing stops at console
	void printStop(const stop & s);

	/// <summary>
	/// Checks if internalID is valid.
	/// </summary>
	/// <param name="id">int id we are testing</param>
	/// <returns>returns true if valid, false otherwise</returns>
	bool isValidInternalID(int id) const;

	// Filter stops by a user search string. Puts matching internalIDs into targetList.
	// Keeps at most 20 results and deduplicates by commonName.
	// This returns internal IDs to avoid dangling pointers if stopsVector is modified.
	void filterStops(std::string_view buffer, std::vector<int>& targetList) const;
	
	//------Getters ------

	//Requires valid internal ID, otherwise exception is thrown.
	const stop& getStop(int internalID) const {
		return stopsVector.at(internalID);
	}

	//Gives reference to stopsvector of manager publicly for read
	const std::vector<stop>& getStopsVector() const {
		return stopsVector;
	}

	//Gives reference for platform mapping
	const std::vector<std::vector<int>>& getNodeToPlatforms() const {
		return nodeToPlatforms;
	}
private:
	GTFSSizes vectorSizes; // Stores default sizes for vectors to reserve
	
	std::vector<stop> stopsVector; //internalID to stop mapping
	std::unordered_map<std::string, int> gtfsToInternal; //GTFS name to internalID mapping

	//InternalID to vector of all the nodes
	std::vector<std::vector<int>> nodeToPlatforms;
};

class TransitManager {
public:
	TransitManager(const GTFSSizes& s = GTFSSizes()) : vectorSizes(s) {}

	//--------------Routes----------
	
	/// <summary>
	/// Loades routes into the internal manager from routes.txt GTFS file
	/// </summary>
	/// <param name="routeFilePath">From where the files are loaded</param>
	/// <returns>true if successful, false otherwise</returns>
	bool loadRoutes(const std::filesystem::path& routeFilePath);
	
	/// <summary>
	/// Getting route object from an internal id
	/// </summary>
	/// <param name="internalID">internalID of the route object wanted</param>
	/// <returns>route object eith given internal id</returns>
	const route& getRoute(int internalID) const {
		return routeVector.at(internalID);
	}

	// Safely expose the entire vector for loops
	const std::vector<route>& getRouteVector() const {
		return routeVector;
	}

	//Gets route internal id from gtfs string
	int getRouteInternalID(const std::string& gtfsID) const;

	//--------------Calendar, services...-----------
	
	/// <summary>
	/// Load services from calendar.txt in GTFS format
	/// </summary>
	/// <param name="calendarFilePath">Filepath to calendar.txt file</param>
	/// <returns>True if successful, false otherwise</returns>
	bool loadCalendar(const std::filesystem::path & calendarFilePath);
	
	/// <summary>
	/// Load all the exceptions to services from calendar_dates.txt in GTFS format
	/// </summary>
	/// <param name="calendarDateFilePath">Filepath to calendar_dates.txt file</param>
	/// <returns>True if successful, false otherwise</returns>
	bool loadCalendarDates(const std::filesystem::path& calendarDateFilePath);

	//gets a service schedule from its internal id
	const serviceCalendar& getService(int internalID) const {
		return calendarVector.at(internalID);
	}

	const int getCalendarVectorSize() {return calendarVector.size();}
	const int getCalendarExceptionsSize() { return calendarExceptions.size(); }

	//Get all calendar exceptions for a specific service id
	const std::vector<serviceException>& getExceptionsForService(int internalID) const {
		return calendarExceptions.at(internalID);
	}

	//Finds the internal ID for a given GTFS service string
	int getServiceInternalID(const std::string& gtfsID) const {
		auto it = calendarGtfsToInternal.find(gtfsID);

		if (it != calendarGtfsToInternal.end()) {
			return it->second;
		}

		return -1; // Service not found
	}

	//-------------------Trips------------------------
	bool loadTrips(const std::filesystem::path& tripsFilePath);

	//Gets a trip object
	const Trip& getTrip(int internalID) const {
		return tripsVector.at(internalID);
	}

	//Gets the whole vector
	const std::vector<Trip>& getTripsVector() const {
		return tripsVector;
	}

	//Gets the internal ID from a given name
	int getTripInternalID(const std::string& gtfsID) const {
		auto it = tripGtfsToInternal.find(gtfsID);
		return (it != tripGtfsToInternal.end()) ? it->second : -1;
	}
	//--------------Connections---------------------
	
	/// <summary>
	/// From stoptimes.txt file in GTFS format creates a vector of connections.
	/// Connection is one possibility of travelling from A to B.
	/// </summary>
	/// <param name="connectionsFile">stop_times.txt location</param>
	/// <param name="sm">Stopmanager reference</param>
	/// <returns>True if succeessful, false otherwise</returns>
	bool loadConnections(const std::filesystem::path& connectionsFile, StopManager& sm);

	const connection& getConnection(int internalID) const {
		return connectionsVector.at(internalID);
	}

	const std::vector<connection>& getConnectionsVector() const {
		return connectionsVector;
	}

	/// <summary>
	/// Load the object's connections from a binary file at the specified path.
	/// </summary>
	/// <param name="binPath">The filesystem path to the output binary file where connections will be read.</param>
	/// <returns>true if the connections were successfully read from the file; false on failure (e.g. path invalid or read error).</returns>
	bool loadConnectionsBinary(const std::filesystem::path& binPath);
	
	/// <summary>
	/// Saves the object's connections to a binary file at the specified path.
	/// </summary>
	/// <param name="binPath">The filesystem path to the output binary file where connections will be written.</param>
	/// <returns>true if the connections were successfully written to the file; false on failure (e.g. path invalid or write error).</returns>
	bool saveConnectionsBinary(const std::filesystem::path& binPath) const;

	//Old debug print
	void printConnection(connection con);


private:
	GTFSSizes vectorSizes;
	
	//Route
	std::vector<route> routeVector;									//Routeinternal to route mapping
	std::unordered_map<std::string, int> routegtfsToInternal;		//RouteGTFS to internal mapping

	//Services/Calendar
	std::vector<serviceCalendar> calendarVector;					//Service internal id to calendar entry mapping
	std::unordered_map<std::string, int> calendarGtfsToInternal;	//service gtfs name to internal mapping

	//For service internal id, exception vector, eg. Outer index = internalServiceID
	std::vector<std::vector<serviceException>> calendarExceptions;

	//Trips
	std::vector<Trip> tripsVector;									//trip internal id to trip mapping
	std::unordered_map<std::string, int> tripGtfsToInternal;		//tripid to gtfs id

	//Connections
	std::vector<connection> connectionsVector;						//Where all A->B are stored
};

#endif // !PREPROCESSOR_H
