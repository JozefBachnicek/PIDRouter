#ifndef ROUTER_H
#define ROUTER_H

#include "preprocessor.h"

#include <vector>
#include <algorithm>

//Interface between UI and Router, eg. what user want to search from router
struct JourneyQuerry {
	int depTimeHour = 0;
	int depTimeMin = 0;
	int departureStopID = -1;
	int arrivalStopID = -1;
	int maxTransfers = 5;

	//Todo add all the accessibility, etc. flags.
};

struct JourneyLeg {
	//Departure info
	std::string depStopName; //Common, pre-normalized
	int depTime;
	std::string depTimeString; //In HH:MM:SS
	std::string depPlatformName; //From stop.txt, there is the letter etc. for platform

	//Arrival info (tha same)
	std::string arrStopName;
	int arrTime;
	std::string arrTimeString;
	std::string arrPlatformName;

	//General info
	int stopCpount;
	int journeyTime; //Precalculated for easy access

	//Vehicle info
	std::string lineName;
	//Todo - all the bools for barrierfree, accessibility, etc. etc....
};

class Router {
private: 
	//Highest interrnal ID in the parsed data
	int stopCount;
	int tripCount;

	//Default upper bound
	const int TRANSFER_DEFAULT = 10;
	
	//Reference to the connectionsVector
	const std::vector<connection>& connectionsVector;

	//Vector saving earliest arrival to a platform
	std::vector<std::vector<int>> stopArTime;
	//Vector saving the connection that brought us to the platform
	std::vector<std::vector<int>> stopArConn;

	//Stores both if we boarded a trip, and how many transfers were needed
	std::vector<int> tripsBoarded;

	int transfercount = 0; // Initialize to 0 or another sensible default
	
	StopManager sm;
public:	
	Router(const std::vector<connection>& conns, int sCount, int tripsCount, StopManager(sm_))
		: connectionsVector(conns), stopCount(sCount), tripCount(tripsCount), sm(sm_) {}

	std::vector<JourneyLeg> routerQuerry(JourneyQuerry querry);


	//To Be private

	std::vector<connection> connectionScan(
		int depTime, int depStopID, int arrStopID, int userTransferCount);
	std::vector<connection> connectionScan(JourneyQuerry querry);

	std::vector<JourneyLeg> humanizeSearchResult(std::vector<connection> connVector);

	


};

#endif // !ROUTER_H
