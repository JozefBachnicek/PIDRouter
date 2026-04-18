#ifndef ROUTER_H
#define ROUTER_H

#include "preprocessor.h"
#include "utils/timeutils.h"

#include <vector>
#include <algorithm>

//Interface between UI and Router, eg. what user want to search from router
struct JourneyQuerry {
	int depTimeHour = 0;
	int depTimeMin = 0;
	int departureStopID = -1;
	int arrivalStopID = -1;
	int maxTransfers = 5;

	int depDate = 0; //In YYYYMMDD format

	//Todo add all the accessibility, etc. flags.
};

struct JourneyLeg {
	//Departure info
	std::string depStopName; //Common, pre-normalized
	int depTime = 0;
	std::string depTimeString; //In HH:MM:SS
	std::string depPlatformName; //From stop.txt, there is the letter etc. for platform

	//Arrival info (the same as dep)
	std::string arrStopName;
	int arrTime = 0;
	std::string arrTimeString;
	std::string arrPlatformName;

	//General info
	int stopCount = 0;
	int journeyTime = 0; //Precalculated for easy access

	//Vehicle info
	std::string lineName;
	int tripID = 0;

	std::string routeColor;
	std::string headsign;
	//Todo - all the bools for barrierfree, accessibility, etc. etc....
};

class Router {
private: 
	//Highest interrnal ID in the parsed data
	int stopCount;
	int tripCount;

	//Default upper bound
	const int TRANSFER_DEFAULT = 10;

	static constexpr int INF = 100000000;
	static constexpr int TRANSFER_PEN_DEFAULT = 120;
	//Reference to the connectionsVector
	const std::vector<connection>& connectionsVector;

	//Vector saving earliest arrival to a platform
    std::vector<int> stopArTime;
    //Vector saving the connection that brought us to the platform
    std::vector<int> stopArConn;

	//Stores both if we boarded a trip, and how many transfers were needed
	std::vector<int> tripsBoarded;

	int transfercount = 0; // Initialize to 0 or another sensible default
	
	// Keep manager references to avoid accidental copies and data divergence
	StopManager& sm;
	TransitManager& tm;

	std::vector<connection> connectionScan(const JourneyQuerry & querry);

	std::vector<JourneyLeg> humanizeSearchResult(const std::vector<connection>& connVector);
	JourneyLeg initJourneyLeg(const connection conn);

	std::vector<bool> generateActiveTrips(int weekDay, int userDay);


public:	
	// Updated constructor to match usage in main.cpp
	Router(StopManager& sm_, TransitManager& tm_)
		: connectionsVector(tm_.getConnectionsVector()),
		  stopCount(static_cast<int>(sm_.getStopsVector().size())),
		  tripCount(static_cast<int>(tm_.getTripsVector().size())),
		  stopArTime(), stopArConn(), tripsBoarded(),
		  sm(sm_), tm(tm_) { }

	std::vector<JourneyLeg> routerQuerry(const JourneyQuerry & querry);

};

#endif // !ROUTER_H
