#include "preprocessor.h"
#include <string>

#include "utils/parserUtils.h"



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

