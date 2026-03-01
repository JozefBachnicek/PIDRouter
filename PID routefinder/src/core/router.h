#ifndef ROUTER_H
#define ROUTER_H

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
	std::string commonName;
	std::string internalName;
	std::vector<std::string> gtfsIds;
	double latitude;
	double longitude;
};

#endif // !ROUTER_H
