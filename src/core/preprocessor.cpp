#include "preprocessor.h"

#include <algorithm>

bool StopManager::loadStops(const std::filesystem::path& stopFile) {
	//Saves the data columns
	struct StopColumns {
		int stop_id = -1;
		int stop_name = -1;
		int stop_lat = -1;
		int stop_lon = -1;
		int zone_id = -1;
		int location_type = -1;
		int platform_code = -1;
		int asw_node_id = -1;
		int asw_stop_id = -1;
		int zone_region_type = -1;
	};

	std::ifstream stopStream(stopFile);
	//Check if file opened successfully
	if (!stopStream.is_open()) {
		std::cout << "Error: Could not open stops.txt at " << stopFile << std::endl;
		return false;
	}

	std::string line;

	//Read header line, if empty, throw error
	if (!std::getline(stopStream, line)) {
		return false;
	}

	//Parse the header names to works with
	auto headers = Parser::parseCsvLine(line);
	StopColumns cols;

	for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
		if (headers[i] == "stop_id") cols.stop_id = i;
		else if (headers[i] == "stop_name") cols.stop_name = i;
		else if (headers[i] == "stop_lat") cols.stop_lat = i;
		else if (headers[i] == "stop_lon") cols.stop_lon = i;
		else if (headers[i] == "zone_id") cols.zone_id = i;
		else if (headers[i] == "location_type") cols.location_type = i;
		else if (headers[i] == "platform_code") cols.platform_code = i;
		else if (headers[i] == "asw_node_id") cols.asw_node_id = i;
		else if (headers[i] == "asw_stop_id") cols.asw_stop_id = i;
		else if (headers[i] == "zone_region_type") cols.zone_region_type = i;
	}

	//Each line is a separately saved stop
	//They are grouped together by nodeID
	stopsVector.reserve(vectorSizes.expectedStops);
	gtfsToInternal.reserve(vectorSizes.expectedStops); 
	while (getline(stopStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = Parser::parseCsvLine(line);
		if (data.empty()) continue;
		if (data.size() < 14) continue; //Invalid line, need to reach all data

		//File structure
		//stop_id,stop_name,stop_lat,stop_lon,zone_id,stop_url,location_type,parent_station,wheelchair_boarding,level_id,platform_code,asw_node_id,asw_stop_id,zone_region_type

		stop newStop;

		std::string gtfsId(data[cols.stop_id]); 
		if (gtfsId.empty()) continue; //Id is mandatory
		newStop.gtfsID = gtfsId;

		newStop.commonName = data[cols.stop_name]; 
		newStop.normalizedName = StringUtils::normalizeString(newStop.commonName);

		float lat = -1.0f, lon = -1.0f;  
		if (!data[cols.stop_lat].empty() && !data[cols.stop_lon].empty()) {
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

		newStop.zoneID = data[cols.zone_id]; //Pid zone number/character 

		//Not sure what stopurl is, skip it for now

		/*Location_type, or data[6]
		* 0 is a platform
		* 1 is a parent station
		* 2 is a entrance/exit point
		* 3 is a node for pathways (everything else)
		* 4 is a boarding area. (From GTFS data)
		* empty are technical points
		* For users, only 0 should be visible
		//In data, only 0 and empty should have an entry in stopsVector (connections go throuhg the technical points)
		//No curent use for 1, and 2/3/4 could be added to support pathways
		//Pathways - footmaps for metro stops - to be implemented very late in dev
		*/
		
		try {
			if (!data[cols.location_type].empty()) newStop.locationType = std::stoi(std::string(data[cols.location_type]));
		}
		catch (...) {newStop.locationType = 0; } //Technical points are empty here, we need them at connections
		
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

		//data[7] Parent station - save the id only
		//Todo

		//data[8] wheelchair boarding
		//Todo

		//data[9] levelID - todo (for pathways)

		//data[10] platform name 
		newStop.platformCode = data[cols.platform_code];

		try {
			//data[11] is asw index for nodeID
			if (!data[cols.asw_node_id].empty()) newStop.nodeID = std::stoi(std::string(data[cols.asw_node_id]));
		}
		catch (...) {
			newStop.nodeID = -1;
		}
		try {
			//data[12] is asw indef for platform
			if (!data[cols.asw_stop_id].empty()) newStop.platformID = std::stoi(std::string(data[cols.asw_stop_id]));
		}
		catch (...) {
			newStop.platformID = -1;
		}

		//data[13] is zone type, from prague gtfs spec, if 0, not for passengers		
		
		std::string passengerFlag(data[cols.zone_region_type]);
		newStop.isPassenger = (passengerFlag != "0" && passengerFlag != "");
		
		//New stop has to be created
		//Create an internal ID for the point
		newStop.internalID = static_cast<int>(stopsVector.size());
		gtfsToInternal[gtfsId] = newStop.internalID;
		
		stopsVector.push_back(newStop);

		if (newStop.nodeID >= 0) {
			if (newStop.nodeID >= static_cast<int>(nodeToPlatforms.size())) {
				nodeToPlatforms.resize(newStop.nodeID + 1);
			}
			nodeToPlatforms[newStop.nodeID].push_back(newStop.internalID);
		}

		//Debug print the stop
		//printStop(stopsVector[newStop.internalID]);
		/*if (newStop.nodeID < 0) {
			printStop(stopsVector[newStop.internalID]);
		}*/
	}	

	//At last, create nodeIDs for technical points (those have none yet)
	for (auto& s : stopsVector) { 
		if (s.nodeID < 0) {
			s.nodeID = nodeToPlatforms.size();
			nodeToPlatforms.resize(s.nodeID + 1);
			nodeToPlatforms[s.nodeID].push_back(s.internalID);
		}
	}

	return true;

}

void StopManager::printStop(const stop& s) {
	std::cout << "Name: " << s.commonName
		<< " | InternalID: " << s.internalID
		<< " | GTFSID: " << s.gtfsID
		<< " | NodeID: " << s.nodeID
		<< " | ispassenger: " << ((s.isPassenger) ? "true" : "false")
		<< " " << s.locationType <<
		std::endl;
}

bool StopManager::isValidInternalID(int id) const {
	return id >= 0 && id < static_cast<int>(stopsVector.size());
}

int StopManager::getInternalID(const std::string& gtfsID) {

	auto it = gtfsToInternal.find(gtfsID);

	if (it != gtfsToInternal.end()) {
		return it->second;
	}

	//No internal found, nothing to do
	std::cout << gtfsID << " wasnt found" << std::endl;
	return -1;
}

void StopManager::filterStops(std::string_view buffer, std::vector<int>& targetList) const {
	targetList.clear();
	if (buffer.empty()) return;

	std::string_view tmp = buffer;
	std::string normSearch = StringUtils::normalizeString(std::string(tmp));
	if (normSearch.empty()) return;

	std::unordered_set<std::string> seenNames;

	for (const auto& s : stopsVector) {
		//Skip if location type isnt for passengers of is unnamed
		if (s.commonName.empty() || !s.isPassenger) continue;

		const std::string& normStop = s.normalizedName;
		if (normStop.find(normSearch) != std::string::npos) {
			//Havent seen it before
			if (seenNames.find(s.commonName) == seenNames.end()) {
				targetList.push_back(s.internalID);
				seenNames.insert(s.commonName);
			}
		}
		if (targetList.size() >= 20) break;
	}
}

bool TransitManager::loadRoutes(const std::filesystem::path& routeFilePath) {
	std::ifstream routeStream(routeFilePath);

	//Check if file opened successfully
	if (!routeStream.is_open()) {
		std::cout << "Error: Could not open routes.txt at " << routeFilePath << std::endl;
		return false;
	}

	std::string line;
	//Empty read header line, if file is empty, return error
	if (!std::getline(routeStream, line)) {
		return false;
	}

	//Each line is a separate route
	while (getline(routeStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = Parser::parseCsvLine(line);
		if (data.empty()) continue;
		if (data.size() < 11) continue; //Invalid line

		//File structure
		//route_id, agency_id, route_short_name, route_long_name, route_type, route_url, route_color, route_text_color, is_night, is_regional, is_substitute_transport
		route newRoute;

		//data[0] - routeID
		newRoute.routeGtfsID = data[0];
		
		//data[2] - route short name, or as people know it, (A, 22, 187)...
		newRoute.routeShortName = data[2];
		
		//Data[4] - route type, see more at GTFS reference (train/bus/ferry/whatever)
		try {
			if (!data[4].empty()) newRoute.routeType = std::stoi(std::string(data[4]));
		}
		catch (...) {
			newRoute.routeType = -1;
		}

		//data[6] is routecolor
		newRoute.routeColor = (!data[6].empty()) ? std::string(data[6]) : "FFFFFF";

		//Append it to the rest of routes
		newRoute.internalID = static_cast<int>(routeVector.size());
		routegtfsToInternal[newRoute.routeGtfsID] = newRoute.internalID;

		routeVector.push_back(newRoute);
	}
	//Everything is alright 
	return true;
}

int TransitManager::getRouteInternalID(const std::string& gtfsID) const {
	auto it = routegtfsToInternal.find(gtfsID);

	if (it != routegtfsToInternal.end()) {
		return it->second;
	}

	return -1; // Route not found
}

bool TransitManager::loadCalendar(const std::filesystem::path& calendarFilePath) {
	std::ifstream calendarStream(calendarFilePath);

	//Check if file opened successfully
	if (!calendarStream.is_open()) {
		std::cout << "Error: Could not open calendar.txt at " << calendarFilePath << std::endl;
		return false;
	}

	std::string line;

	//Empty read header line, if file is empty, return error
	if (!std::getline(calendarStream, line)) {
		return false;
	}

	//Each line is a separate route
	while (getline(calendarStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = Parser::parseCsvLine(line);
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
			return false;
		}

		//Data[9] - date til
		try {
			if (!data[9].empty()) newService.endDate = std::stoi(std::string(data[9]));
		}
		catch (...) {
			return false;
		}

		//Append it to the rest of routes
		newService.internalServiceID = static_cast<int>(calendarVector.size());
		calendarGtfsToInternal[newService.serviceGtfsId] = newService.internalServiceID;

		calendarVector.push_back(newService);
	}
	calendarExceptions.resize(calendarVector.size());
	//Everything is alright 
	return true;
}

bool TransitManager::loadCalendarDates(const std::filesystem::path& calendarDatesPath) {
	std::ifstream datesStream(calendarDatesPath);

	if (!datesStream.is_open()) {
		std::cout << "Error: Could not open calendar_dates.txt at " << calendarDatesPath << std::endl;
		return false;
	}

	std::string line;
	Parser parser;

	//Skip header, if empty, throw error
	if (!std::getline(datesStream, line)) return false;

	while (std::getline(datesStream, line)) {
		if (line.empty()) continue;

		auto data = parser.parseCsvLine(line);
		if (data.size() < 3) continue;

		//File structure: service_id, date, exception_type
		std::string serviceGtfsId(data[0]);

		//Find internalService ID
		int internalServiceID = getServiceInternalID(serviceGtfsId);
        if (internalServiceID == -1) continue;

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

	return true;
}

bool TransitManager::loadTrips(const std::filesystem::path& tripsFilePath) {
	std::ifstream tripsStream(tripsFilePath);

	if (!tripsStream.is_open()) {
		std::cout << "Error: Could not open trips.txt at " << tripsFilePath << std::endl;
		return false;
	}

	std::string line;

	//Skip header, if empty, throw error
	if (!std::getline(tripsStream, line)) return false;

	//There are roughly 86000 trips in the file 
	tripsVector.reserve(vectorSizes.expectedTrips);
	tripGtfsToInternal.reserve(vectorSizes.expectedTrips);

	std::string tempRouteId;
	std::string tempServiceId;

	while (std::getline(tripsStream, line)) {
		if (line.empty()) continue;

		auto data = Parser::parseCsvLine(line);
		if (data.size() < 10) continue;

		//File structure
		//route_id, service_id, trip_id, trip_headsign, trip_short_name, direction_id, 
		//block_id, shape_id, wheelchair_accessible, bikes_allowed, exceptional, sub_agency_id, headsign_icons
		
		Trip newTrip;
		
		//data[0] is gtfs routeId, save only the integer (we already loaded routes)
		tempRouteId = data[0];
		//data[1] is service id, matching the trip to a service (and therefore when it runs)
		tempServiceId = data[1];

		int intRouteId = getRouteInternalID(tempRouteId);
		int intServiceId = getServiceInternalID(tempServiceId);

		// If either the route or the service doesn't exist, this trip is invalid
		if (intRouteId == -1 || intServiceId == -1) continue;

		newTrip.routeId = intRouteId;
		newTrip.serviceId = intServiceId;

		//data[2] is gtfs id of the given trip
		newTrip.tripGtfs = data[2];

		//Data[3] - destination of the vehicle ("sign at top of the tram")
		newTrip.headsign = data[3];

		
		//Append it to the rest of trips
		newTrip.internalID = static_cast<int>(tripsVector.size());
		tripGtfsToInternal[newTrip.tripGtfs] = newTrip.internalID;

		tripsVector.push_back(newTrip);
	}

	return true;
}
	

void TransitManager::printConnection(connection con) {
	std::cout << "Dep. ID " << con.departureStopID
		<< "Arr. ID " << con.arrivalStopID
		<< "Dep. Time " << con.departureTime
		<< "Arr. Time" << con. arrivalTime << std::endl;

}

bool TransitManager::loadConnections(const std::filesystem::path & connectionsFile, StopManager& sm) {
		
	std::ifstream connStream(connectionsFile);

	if (!connStream.is_open()) {
		std::cout << "Error: Could not open trips.txt at " << connectionsFile << std::endl;
		return false;
	}

	std::string line;


	int currentTripInternalId = -1;
	int lastStopInternal = -1;
	int lastDepartureTime = -1;

	//The file has ~1.6M lines
	connectionsVector.reserve(vectorSizes.expectedConnections);

	//Skip Header
	if (!std::getline(connStream, line)) return false;


	//Loading line by line, connection is between two lines itself (skipping technical points)
	while (std::getline(connStream, line)) {
		if (line.empty()) continue;

		//File structure
		//trip_id, arrival_time, departure_time, stop_id, stop_sequence, stop_headsign, pickup_type, drop_off_type, shape_dist_traveled, trip_operation_type, bikes_allowed, stop_icons, headsign_icons
		auto data = Parser::parseCsvLine(line);
		if (data.size() < 8) continue;

		//data[0] has the string gtfsID
		int thisLineTripId = getTripInternalID(std::string(data[0]));
		if (thisLineTripId == -1) continue;

		//Trip changed, we are on a new one, reset current, there in no last
		if (thisLineTripId != currentTripInternalId) {
			currentTripInternalId = thisLineTripId;
			lastStopInternal = -1;
		}

		//Data[1] and data[2] are arrival and departure times to the stop
		int arrTime = GTFSTimeToSecFast(data[1]);
		int depTime = GTFSTimeToSecFast(data[2]);

		//data[3] is the gtfs stop index
		int stopIdx = sm.getInternalID(std::string(data[3]));

		if (stopIdx < 0) continue; // -1 or -2 means invalid/missing stop, skip it

		// data[6] and 7 are for checking if we can pick up/drop off
		std::string_view pickupType = data[6];
		std::string_view dropOffType = data[7];
		bool canPickup = (pickupType != "1");
		bool canDropOff = (dropOffType != "1");

		//If it is a technical point, skip it (it will be picked up by the next one)
		if (!canPickup && !canDropOff) {
			continue;
		}

		//Create the connection
		if (lastStopInternal != -1 && lastStopInternal != stopIdx) {
			connectionsVector.push_back({
				lastStopInternal,
				stopIdx,
				lastDepartureTime,
				arrTime,
				currentTripInternalId
				});
		}

		//Update the last stop
		lastStopInternal = stopIdx;
		lastDepartureTime = depTime;
	}

	//Connection scan algorithm requires the connections to be sorted by departure time
	std::sort(connectionsVector.begin(), connectionsVector.end(), [](const connection& a, const connection& b) {
		return a.departureTime < b.departureTime;
		});

	return true;
}

bool TransitManager::saveConnectionsBinary(const std::filesystem::path& binPath) const {

    // Use std::ios::trunc to ensure we overwrite any old data
    std::ofstream out(binPath, std::ios::binary | std::ios::trunc);

    if (!out) {
        std::cerr << "Failed to open " << binPath << " for writing" << std::endl;
        return false;
    }

    size_t cSize = connectionsVector.size();
    out.write(reinterpret_cast<const char*>(&cSize), sizeof(cSize));
    if (cSize > 0) {
        out.write(reinterpret_cast<const char*>(connectionsVector.data()), cSize * sizeof(connection));
    }
	return true;
}

bool TransitManager::loadConnectionsBinary(const std::filesystem::path& binPath) {
	

    std::ifstream in(binPath, std::ios::binary);

    if (!in.is_open()) {
        std::cerr << "Binary cache not found: " << binPath << std::endl;
        return false;
    }

    size_t cSize = 0;
    if (!in.read(reinterpret_cast<char*>(&cSize), sizeof(cSize))) return false;

    //Sanity check to prevent bad alloc if file is corrupted
	if ((cSize > vectorSizes.maxSafeConnections) || (vectorSizes.minSafeConnections > cSize)) {
		std::cerr << "Binary file header looks corrupted!" << std::endl;
		return false;
	}

    connectionsVector.resize(cSize);
    if (cSize > 0) {
        in.read(reinterpret_cast<char*>(connectionsVector.data()), cSize * sizeof(connection));
    }

	return true;
}
