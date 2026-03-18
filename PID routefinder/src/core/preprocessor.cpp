#include "preprocessor.h"
#include <string>
#include <string_view>
#include <filesystem>
#include "utils/parserUtils.h"
#include "utils/timeutils.h"



void StopManager::updateStop(int internal, float lat, float lon, std::string gtfsID) {
	stop &st = stopsVector[internal];

	st.platformGTFSIDs.push_back(gtfsID);

	//Recalculate average location of stops
	st.lat = ((st.platformGTFSIDs.size() - 1) * st.lat + lat) / st.platformGTFSIDs.size();
	st.lon = ((st.platformGTFSIDs.size() - 1) * st.lon + lon) / st.platformGTFSIDs.size();

}

void StopManager::printStop(const stop& s) {
	std::cout << "Name: " << s.commonName
		<< " | InternalID: " << s.internalID
		<< " | NodeID: " << s.nodeID
		<< " | Pos: (" << s.lat << ", " << s.lon << ")"
		<< "\nPlatforms: ";
	
	for (size_t i = 0; i < s.platformGTFSIDs.size(); i++) {
		std::cout << s.platformGTFSIDs[i];
		
		if (i < s.platformGTFSIDs.size() - 1) {
			std::cout << ", ";
		}
	}

	std::cout << "\n" << std::string(30, '-') << std::endl;
}

int StopManager::getInternalID(std::string gtfsID) {
	
	auto it = gtfsToInternal.find(gtfsID);

	if (it != gtfsToInternal.end()) {
		return it->second;
	}

	//No internal found, nothing to do
	return -1;
}

void StopManager::loadStops(std::ifstream& stopFile) {
	std::string line;
	Parser parser;
	StringUtils stringUtils;
	
	//Empty read first line, if empty, safely returnf
	if (!std::getline(stopFile, line)) {
		return;
	}
	while(getline(stopFile, line)) {
		if (line.empty()) continue;
		auto data = parser.parseCsvLine(line);
		if (data.empty()) continue;

		if (data.size() < 4) continue; //Invalid line



		//File structure
		//stop_id,stop_name,stop_lat,stop_lon,zone_id,stop_url,location_type,parent_station,wheelchair_boarding,level_id,platform_code,asw_node_id,asw_stop_id,zone_region_type
		std::string gtfsId(data[0]);
		std::string stopName(data[1]);
		float lat, lon;
		try {
			lat = std::stof(std::string(data[2]));
			lon = std::stof(std::string(data[3]));
		}
		catch (...) {
			lat = -1; //Preemptively both are invalid
			lon = -1;
		}

		stringUtils.trim(gtfsId);
		if (gtfsId.empty()) continue;

		

		int node = parser.parseAswNode(gtfsId);
		int platform = parser.parseAswPlatform(gtfsId);

		auto it = nodeIdToInternalId.find(node);

		//If nodeId to internal exists, update the stop object in stopsVector
		if (it != nodeIdToInternalId.end()) {
			int internal = nodeIdToInternalId[node];
			updateStop(internal, lat, lon, gtfsId);
			gtfsToInternal[gtfsId] = internal;

			//debug print the updated stop
			//printStop(stopsVector[internal]);
			continue;
		}

		//New stop has to be created
		stop newStop;
		newStop.nodeID = node;
		newStop.commonName = stopName;
		newStop.internalID = static_cast<int>(stopsVector.size());
		nodeIdToInternalId[node] = newStop.internalID;
		stopsVector.push_back(newStop);

		//Update the new stop
		updateStop(newStop.internalID, lat, lon, gtfsId);

		//Debug print the stop again
		//printStop(stopsVector[newStop.internalID]);
	}	
}

void ConnectionManager::printConnection(connection con) {
	std::cout << "Dep. ID " << con.departureStopID
		<< "Arr. ID " << con.arrivalStopID
		<< "Dep. Time " << con.departureTime
		<< "Arr. Time" << con. arrivalTime << std::endl;

}

void ConnectionManager::loadConnections(std::ifstream& file, StopManager& sm) {
	std::string line;
	Parser parser;
	StringUtils stringutils;

	//Persistent storage for current trip
	std::string currentTripIdString;
	//Pointer at the trip Im in (for quicker compares)
	std::string_view lastTripIdView;

	int lastStopInternal = -1;
	int lastDepartureTime = -1;
	int currentTripInternalId = -1;
	int tripCounter = 0;

	//Map to save TripIDs as internal integers
	std::unordered_map<std::string, int> tripMap;

	//Skip Header
	if (!std::getline(file, line)) return;

	//The file has ~1,6M lines, trips roughly 80000
	connectionsVector.reserve(1600000);
	tripInternalToName.reserve(100000);
	while (std::getline(file, line)) {
		if (line.empty()) continue;

		//File structure
		//trip_id, arrival_time, departure_time, stop_id, stop_sequence, stop_headsign, pickup_type, drop_off_type, shape_dist_traveled, trip_operation_type, bikes_allowed, stop_icons, headsign_icons
		auto fields = parser.parseCsvLine(line);
		if (fields.size() < 4) continue;

		std::string_view tripIdView = fields[0];

		if (tripIdView != lastTripIdView) {
			// 1. Check the map using the string_view first (C++20 heterogeneous lookup)
			// If not C++20, we convert to string for the lookup
			std::string tempId(tripIdView);
			auto it = tripMap.find(tempId);

			if (it == tripMap.end()) {
				//New trip - nove it to storage
				int newId = tripCounter++;
				tripMap[tempId] = newId;
				tripInternalToName.push_back(std::move(tempId));

				currentTripInternalId = newId;
			}
			else {
				currentTripInternalId = it->second;
			}
			lastTripIdView = tripInternalToName[currentTripInternalId];

			lastStopInternal = -1;
		}

		//Parse time
		int arrTime = GTFSTimeToSecFast(std::string(fields[1]));
		int depTime = GTFSTimeToSecFast(std::string(fields[2]));

		//Get the internal Stop ID
		std::string stopGtfsString(fields[3]);
		int stopIdx = sm.getInternalID(stopGtfsString);

		if (stopIdx == -1) {
			// This stop wasn't found in stops.txt! (Missing data or GTFS mismatch).
			// We must break the trip continuity so we don't draw a connection to the void.
			lastStopInternal = -1;
			continue;
		}

		//Create a connection from departure from previous to arrival to current
		if (lastStopInternal != -1 && lastStopInternal != stopIdx) {
			connectionsVector.push_back({
				lastStopInternal,
				stopIdx,
				lastDepartureTime,
				arrTime,
				currentTripInternalId
				});

			//Debug print this connection
			//printConnection(connectionsVector.back());
		}

		//Update the last things to be working
		lastStopInternal = stopIdx;
		lastDepartureTime = depTime;
	}

	//Connection scan algorhithm requires the connections to be sorted by connections time
	std::sort(connectionsVector.begin(), connectionsVector.end(), [](const connection& a, const connection& b) {
		return a.departureTime < b.departureTime;
		});
}

void ConnectionManager::saveBinary(const std::filesystem::path& dataPath) {
	std::filesystem::path binPath = dataPath / "connections.bin";
	// Use std::ios::trunc to ensure we overwrite any old data
	std::ofstream out(binPath, std::ios::binary | std::ios::trunc);

	if (!out) {
		std::cerr << "Failed to open " << binPath << " for writing" << std::endl;
		return;
	}

	size_t cSize = connectionsVector.size();
	out.write(reinterpret_cast<const char*>(&cSize), sizeof(cSize));
	out.write(reinterpret_cast<const char*>(connectionsVector.data()), cSize * sizeof(connection));
}

void ConnectionManager::loadBinary(const std::filesystem::path& dataPath) {
	std::filesystem::path binPath = dataPath / "connections.bin";
	std::ifstream in(binPath, std::ios::binary);

	if (!in.is_open()) {
		std::cerr << "Binary cache not found: " << binPath << std::endl;
		return;
	}

	size_t cSize = 0;
	if (!in.read(reinterpret_cast<char*>(&cSize), sizeof(cSize))) return;

	// Sanity check to prevent bad alloc if file is corrupted
	if (cSize > 10000000) { // e.g., max 10 million connections for Prague
		std::cerr << "Binary file header looks corrupted!" << std::endl;
		return;
	}

	connectionsVector.resize(cSize);
	in.read(reinterpret_cast<char*>(connectionsVector.data()), cSize * sizeof(connection));
}

void ConnectionManager::saveTripsMapping(const std::filesystem::path& dataPath) {
	std::ofstream outTrips(dataPath / "trips.bin", std::ios::binary);

	if (!outTrips.is_open()) {
		std::cerr << "Binary cache not found: " << (dataPath / "trips.bin") << std::endl;
		return;
	}
	for (const auto& name : tripInternalToName) {
		uint16_t len = static_cast<uint16_t>(name.size());
		outTrips.write(reinterpret_cast<char*>(&len), sizeof(len));
		outTrips.write(name.data(), len);
	}
}

void ConnectionManager::loadTripsMapping(const std::filesystem::path& dataPath) {
	std::ifstream inTrips(dataPath / "trips.bin", std::ios::binary);
	std::string tempName;

	if (!inTrips.is_open()) {
		std::cerr << "Binary cache not found: " << (dataPath / "trips.bin") << std::endl;
		return;
	}

	while (true) {
		uint16_t len;
		if (!inTrips.read(reinterpret_cast<char*>(&len), sizeof(len))) break;
		tempName.resize(len);
		inTrips.read(&tempName[0], len);
		tripInternalToName.push_back(tempName);
	}
}