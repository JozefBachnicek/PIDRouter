#ifndef ROUTER_H
#define ROUTER_H

#include "preprocessor.h"

#include <vector>

class Router {
private: 
	//Highest interrnal ID in the parsed data
	int stopCount;
	int tripCount;

	//Default upper bound
	int transferCount = 10;
	
	//Reference to the connectionsVector
	const std::vector<connection>& connectionsVector;

	//Vector saving earliest arrival to a stop
	std::vector<int> stopArTime;
	//Vector saving the connectionindex, by which we got there
	std::vector<int> stopArConn;

	//Stores both if we boarded a trip, and how many transfers were needed
	std::vector<int> tripsBoarded;

	
public:
	Router(const std::vector<connection>& conns, int sCount, int tripsCount)
		: connectionsVector(conns), stopCount(sCount), tripCount(tripsCount) {}

	std::vector<connection> connectionScan(
		int depTime, int depStopID, int arrStopID, int userTransferCount);
	



};

#endif // !ROUTER_H
