#include "preprocessor.h"



void StopManager::printStop(const stop& s) {
	//Old version for the old stop struct (less data), is backwards compatible
	std::cout << "Name: " << s.commonName
		<< " | InternalID: " << s.internalID
		<< " | GTFSID: " << s.gtfsID
		<< " | NodeID: " << s.nodeID
		<< " | ispassenger: " << ((s.isPassenger) ? "true" : "false") 
		<< " " << s.locationType <<
		std::endl;
}

int StopManager::getInternalID(std::string gtfsID) {
	
	auto it = gtfsToInternal.find(gtfsID);

	if (it != gtfsToInternal.end()) {
		return it->second;
	}

	//No internal found, nothing to do
	std::cout << gtfsID << " wasnt found" << std::endl;
	return -2;
}

int StopManager::loadStops(const std::filesystem::path & stopFile) {
	
	std::ifstream stopStream(stopFile);

	//Check if file opened successfully
	if (!stopStream.is_open()) {
		std::cout << "Error: Could not open stops.txt at " << stopFile << std::endl;
		return 1;
	}


	std::string line;
	Parser parser;
	StringUtils stringUtils;
	

	//Empty read header line, if file is empty, return error
	if (!std::getline(stopStream, line)) {
		return 1;
	}

	//Each line is a separately saved platform
	while (getline(stopStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = parser.parseCsvLine(line);
		if (data.empty()) continue;
		if (data.size() < 14) continue; //Invalid line, need to reach asw columns

		//File structure
		//stop_id,stop_name,stop_lat,stop_lon,zone_id,stop_url,location_type,parent_station,wheelchair_boarding,level_id,platform_code,asw_node_id,asw_stop_id,zone_region_type

		stop newStop;

		//Id is mandatory
		std::string gtfsId(data[0]);
		stringUtils.trim(gtfsId);
		if (gtfsId.empty()) continue;
		newStop.gtfsID = gtfsId;

		//Common name of the platform/point/whatever
		newStop.commonName = data[1];
		newStop.normalizedName = stringUtils.normalizeString(newStop.commonName);

		//Parse latitude longitude 
		float lat = -1.0f, lon = -1.0f;
		if (!data[2].empty() && !data[3].empty()) {
			try {
				lat = std::stof(std::string(data[2]));
				lon = std::stof(std::string(data[3]));
			}
			catch (...) {
				lat = -1.0f;
				lon = -1.0f;
			}
		}
		newStop.lat = lat;
		newStop.lon = lon;

		//Pid zone number/character 
		newStop.zoneID = data[4];

		//Not sure what stopurl is, skip it for now

		/*Location_type, or data[6]
		//0 is a platform
		//1 is a parent station
		//2 is a entrance/exit point
		//3 is a node for pathways (everything else)
		//4 is a boarding area.
		//For users, only 0 should be visible
		//In data, only 0 should have an entry in stopsVector
		//No cuurent use for 1, and 2/3/4 could be added to support pathways better
		//Pathways - footmaps for metro stops - to be implemented very late in dev
		*/
		
		try {
			if (!data[6].empty()) newStop.locationType = std::stoi(std::string(data[6]));
		}
		catch (...) {newStop.locationType = 0; }
		
		if (newStop.locationType != 0) {
			/*Parent station - parent logic to be implemented if needed
			//Basically, Mustek is parent station for both Mustek and
			//Vaclavske Namesti, yet both can be looked up separately
			//For now, I stick to grouping by nodeID (which usually work the same)
			//As a result, skip those without adding the new stop*/
			/*Entry/Exit point, nodes, boarding etc.
			If I would navigate user out of metro etc.
			Not used in current version, and since no connection leads there
			it should not be saved in the stopsVector*/
			continue;
		}

		//All the remaining should be added

		//data[7] Parent station - save the id only
		//Todo

		//data[8] wheelchair boarding
		//Todo

		//data[9] levelID - todo

		//data[10] platform name 
		newStop.platformCode = data[10];

		try {
			//data[11] is asw index for nodeID
			if (!data[11].empty()) newStop.nodeID = std::stoi(std::string(data[11]));
		}
		catch (...) {
			newStop.nodeID = -1;
		}
		try {
			if (!data[11].empty()) newStop.platformID = std::stoi(std::string(data[12]));
		}
		catch (...) {
			newStop.platformID = -1;
		}

		//data[13] is zone type, from prague gtfs spec, if 0, not for passengers		
		newStop.isPassenger = (data[13] != "0" && data[13] != "");
		
		
		//New stop has to be created
		//Create an internal ID for the point
		newStop.internalID = static_cast<int>(stopsVector.size());
		gtfsToInternal[gtfsId] = newStop.internalID;
		
		stopsVector.push_back(newStop);
		if (newStop.nodeID >= 0) {
			if (newStop.nodeID >= nodeToPlatforms.size()) {
				nodeToPlatforms.resize(newStop.nodeID + 1);
			}
			nodeToPlatforms[newStop.nodeID].push_back(newStop.internalID);
		}

		//Debug print the stop again
		//printStop(stopsVector[newStop.internalID]);
		/*if (newStop.nodeID < 0) {
			printStop(stopsVector[newStop.internalID]);
		}*/
	}	

	//At last, create nodeIDs for technical points (those have none)
	for (auto& s : stopsVector) { 
		if (s.nodeID < 0) {
			s.nodeID = nodeToPlatforms.size();
			nodeToPlatforms.resize(s.nodeID + 1);
			nodeToPlatforms[s.nodeID].push_back(s.internalID);
		}
	}

	return 0;

}

int ConnectionManager::loadRoutes(const std::filesystem::path& routeFilePath) {
	std::ifstream routeStream(routeFilePath);

	//Check if file opened successfully
	if (!routeStream.is_open()) {
		std::cout << "Error: Could not open routes.txt at " << routeFilePath << std::endl;
		return 1;
	}

	std::string line;
	Parser parser;

	//Empty read header line, if file is empty, return error
	if (!std::getline(routeStream, line)) {
		return 1;
	}

	//Each line is a separate route
	while (getline(routeStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = parser.parseCsvLine(line);
		if (data.empty()) continue;
		if (data.size() < 11) continue; //Invalid line

		//File structure
		//route_id, agency_id, route_short_name, route_long_name, route_type, route_url, route_color, route_text_color, is_night, is_regional, is_substitute_transport
		route newRoute;

		//data[0] - routeID
		newRoute.routeGtfsID = data[0];
		
		//data[2] - route short name, or as people know it
		newRoute.routeShortName = data[2];
		
		//Data[4] - route type, see more at GTFS reference (train/bus/ferry/whatever)
		try {
			if (!data[4].empty()) newRoute.routeType = std::stoi(std::string(data[4]));
		}
		catch (...) {
			newRoute.routeType = -1;
		}

		//Append it to the rest of routes
		newRoute.internalID = static_cast<int>(routeVector.size());
		routegtfsToInternal[newRoute.routeGtfsID] = newRoute.internalID;

		routeVector.push_back(newRoute);
	}
	//Everything is alright 
	return 0;
}

int ConnectionManager::loadCalendar(const std::filesystem::path& calendarFilePath) {
	std::ifstream calendarStream(calendarFilePath);

	//Check if file opened successfully
	if (!calendarStream.is_open()) {
		std::cout << "Error: Could not open calendar.txt at " << calendarFilePath << std::endl;
		return 1;
	}

	std::string line;
	Parser parser;

	//Empty read header line, if file is empty, return error
	if (!std::getline(calendarStream, line)) {
		return 1;
	}

	//Each line is a separate route
	while (getline(calendarStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = parser.parseCsvLine(line);
		if (data.empty()) continue;
		if (data.size() < 10) continue; //Invalid line

		//File structure
		//service_id, monday, tuesday, wednesday, thursday, friday, saturday, sunday, start_date, end_date

		serviceCalendar newService;

		//data[0] - serviceID
		newService.serviceGtfsId = data[0];

		//Data[1:8] are days in the week
		for (int i = 0; i < 7; i++) {
			newService.days[i] = (data[i + 1] == "1");
		}

		//Data[8] - date from
		try {
			if (!data[8].empty()) newService.startDate = std::stoi(std::string(data[8]));
		}
		catch (...) {
			return 1;
		}

		//Data[9] - date til
		try {
			if (!data[9].empty()) newService.endDate = std::stoi(std::string(data[9]));
		}
		catch (...) {
			return 1;
		}

		//Append it to the rest of routes
		newService.internalServiceID = static_cast<int>(calendarVector.size());
		calendarGtfsToInternal[newService.serviceGtfsId] = newService.internalServiceID;

		calendarVector.push_back(newService);
		calendarExceptions.resize(calendarVector.size());
	}
	calendarExceptions.resize(calendarVector.size());
	//Everything is alright 
	return 0;
}

int ConnectionManager::loadCalendarDates(const std::filesystem::path& calendarDatesPath) {
	std::ifstream datesStream(calendarDatesPath);

	if (!datesStream.is_open()) {
		std::cout << "Error: Could not open calendar_dates.txt at " << calendarDatesPath << std::endl;
		return 1;
	}

	std::string line;
	Parser parser;

	//Skip header, if empty, throw error
	if (!std::getline(datesStream, line)) return 1;

	while (std::getline(datesStream, line)) {
		if (line.empty()) continue;

		auto data = parser.parseCsvLine(line);
		if (data.size() < 3) continue;

		//File structure: service_id, date, exception_type
		std::string serviceGtfsId(data[0]);

		//Find internalService ID
		auto it = calendarGtfsToInternal.find(serviceGtfsId);
		if (it == calendarGtfsToInternal.end()) {
			continue; //Exception for a service we don't have, ignore
		}

		int internalServiceID = it->second;

		// Create the exception
		serviceException newException;
		try {
			newException.exceptionDate = std::stoi(std::string(data[1]));
			newException.exceptionType = std::stoi(std::string(data[2]));
		}
		catch (...) {
			continue; //Skip malformed lines
		}

		// Add it to the correct service's exception list
		calendarExceptions[internalServiceID].push_back(newException);
	}

	return 0;
}

int ConnectionManager::loadTrips(const std::filesystem::path& tripsFilePath) {
	std::ifstream tripsStream(tripsFilePath);

	if (!tripsStream.is_open()) {
		std::cout << "Error: Could not open trips.txt at " << tripsFilePath << std::endl;
		return 1;
	}

	std::string line;
	Parser parser;

	//Skip header, if empty, throw error
	if (!std::getline(tripsStream, line)) return 1;

	//There are roughly 86000 trips in the file 
	tripsVector.reserve(90000);
	while (std::getline(tripsStream, line)) {
		if (line.empty()) continue;

		auto data = parser.parseCsvLine(line);
		if (data.size() < 10) continue;

		//File structure
		//route_id, service_id, trip_id, trip_headsign, trip_short_name, direction_id, 
		//block_id, shape_id, wheelchair_accessible, bikes_allowed, exceptional, sub_agency_id, headsign_icons
		
		Trip newTrip;

		//data[0] is gtfs routeId, save only the integer (we already loaded routes)
		auto routeIt = routegtfsToInternal.find(std::string(data[0]));
		//data[1] is service id, matching the trip to a service (and therefore when it runs)
		auto serviceIt = calendarGtfsToInternal.find(std::string(data[1]));

		//If any of those are missing, skip it as it is an invalid trip
		if (routeIt == routegtfsToInternal.end() || serviceIt == calendarGtfsToInternal.end()) {
			continue;
		}

		if (routeIt != routegtfsToInternal.end()) newTrip.routeId = routeIt->second;
		if (serviceIt != calendarGtfsToInternal.end()) newTrip.serviceId = serviceIt->second;

		//data[2] is gtfs id of the given trip
		newTrip.tripGtfs = data[2];

		//Data[3] - destination of the vehicle ("sign at top of the tram")
		newTrip.direction = data[3];

		
		//Append it to the rest of trips
		newTrip.internalID = static_cast<int>(tripsVector.size());
		tripGtfsToInternal[newTrip.tripGtfs] = newTrip.internalID;

		tripsVector.push_back(newTrip);
	}

	return 0;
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

	//Stores the previous trip
	int lastStopInternal = -1;
	int lastDepartureTime = -1;

	//Stores the now read trip
	int currentTripInternalId = -1;
	int tripCounter = 0;

	//Map to save TripIDs as internal integers
	std::unordered_map<std::string, int> tripMap;

	//Skip Header
	if (!std::getline(file, line)) return;

	//The file has ~1,6M lines, trips roughly 80000
	connectionsVector.reserve(1600000);
	tripInternalToName.reserve(100000);
	
	//Loading line by line, connection is between two lines itself (skipping technical points)
	while (std::getline(file, line)) {
		if (line.empty()) continue;

		//File structure
		//trip_id, arrival_time, departure_time, stop_id, stop_sequence, stop_headsign, pickup_type, drop_off_type, shape_dist_traveled, trip_operation_type, bikes_allowed, stop_icons, headsign_icons
		auto fields = parser.parseCsvLine(line);
		if (fields.size() < 4) continue;

		std::string_view tripIdView = fields[0];

		//Parse time
		int arrTime = GTFSTimeToSecFast(std::string(fields[1]));
		int depTime = GTFSTimeToSecFast(std::string(fields[2]));

		//Get the internal Stop ID
		std::string stopGtfsString(fields[3]);
		int stopIdx = sm.getInternalID(stopGtfsString);

		std::string_view pickupType = fields[6];
		std::string_view dropOffType = fields[7];
		bool canPickup = (pickupType != "1");
		bool canDropOff = (dropOffType != "1");

		// If it is strictly a technical pass-through point, skip it
		if (!canPickup && !canDropOff) {
			continue;
		}
		if (stopIdx == -2) {
			throw ("reading internal that doesnt exist");
		}

		if (tripIdView != lastTripIdView) {
			//We changed the trip, no connection created?, update stuff

			std::string tempId(tripIdView);
			auto it = tripMap.find(tempId);

			//Should be sorted, so else shouldnt happen should be obsolete, but better safe than sorry
			if (it == tripMap.end()) {
				//New trip what we havent seen - nove it to storage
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

		if (stopIdx == -1) {
			continue;
			//Current stop is a technical one only, the next line will have it covered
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
	std::filesystem::path binPath = dataPath;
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
	
	std::filesystem::path binPath = dataPath;
	std::ifstream in(binPath, std::ios::binary);

	if (!in.is_open()) {
		std::cerr << "Binary cache not found: " << binPath << std::endl;
		return;
	}

	size_t cSize = 0;
	if (!in.read(reinterpret_cast<char*>(&cSize), sizeof(cSize))) return;

	//Sanity check to prevent bad alloc if file is corrupted
	if (cSize > 10000000) { //Prague has roughly 1,6m 
		std::cerr << "Binary file header looks corrupted!" << std::endl;
		return;
	}

	connectionsVector.resize(cSize);
	in.read(reinterpret_cast<char*>(connectionsVector.data()), cSize * sizeof(connection));
}

void ConnectionManager::saveTripsMapping(const std::filesystem::path& dataPath) {
	std::ofstream outTrips(dataPath, std::ios::binary);

	if (!outTrips.is_open()) {
		std::cerr << "Binary cache not found: " << (dataPath) << std::endl;
		return;
	}
	for (const auto& name : tripInternalToName) {
		uint16_t len = static_cast<uint16_t>(name.size());
		outTrips.write(reinterpret_cast<char*>(&len), sizeof(len));
		outTrips.write(name.data(), len);
	}
}

void ConnectionManager::loadTripsMapping(const std::filesystem::path& dataPath) {
	std::ifstream inTrips(dataPath, std::ios::binary);
	std::string tempName;

	if (!inTrips.is_open()) {
		std::cerr << "Binary cache not found: " << (dataPath) << std::endl;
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