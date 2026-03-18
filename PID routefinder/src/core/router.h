#ifndef ROUTER_H
#define ROUTER_H

#include "preprocessor.h"

#include <vector>
#include <algorithm>

struct Route {
	int totalTransfers;
	int arrivalTime;
	std::vector<connection> segments;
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

	//Vector saving earliest arrival to a stop
	std::vector<int> stopArTime;
	//Vector saving the connectionindex (in the vector)
	//, by which we got there
	std::vector<int> stopArConn;

	//Stores both if we boarded a trip, and how many transfers were needed
	std::vector<int> tripsBoarded;

	int transfercount = 0; // Initialize to 0 or another sensible default
	
public:	
	Router(const std::vector<connection>& conns, int sCount, int tripsCount)
		: connectionsVector(conns), stopCount(sCount), tripCount(tripsCount) {}

	std::vector<connection> connectionScan(
		int depTime, int depStopID, int arrStopID, int userTransferCount);
	


};

#endif // !ROUTER_H
