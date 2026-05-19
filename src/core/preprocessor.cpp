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
	
	struct RouteColumns {
		int route_id = -1;
		int route_short_name = -1;
		int route_type = -1;
		int route_color = -1;
	};

	std::ifstream routeStream(routeFilePath);

	//Check if file opened successfully
	if (!routeStream.is_open()) {
		std::cout << "Error: Could not open routes.txt at " << routeFilePath << std::endl;
		return false;
	}

	std::string line;

	//Read header line, if empty, return error
	if (!std::getline(routeStream, line)) {
		return false;
	}

	//Parse the header names to work with
	auto headers = Parser::parseCsvLine(line);
	RouteColumns cols;

	for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
		if (headers[i] == "route_id") cols.route_id = i;
		else if (headers[i] == "route_short_name") cols.route_short_name = i;
		else if (headers[i] == "route_type") cols.route_type = i;
		else if (headers[i] == "route_color") cols.route_color = i;
	}

	//Each line is a separate route
	while (getline(routeStream, line)) {
		if (line.empty()) continue; //Empty line is skipped

		auto data = Parser::parseCsvLine(line);
		if (data.empty()) continue;

		route newRoute;

		// route_id (Mandatory)
		if (cols.route_id >= data.size() || data[cols.route_id].empty()) continue;
		newRoute.routeGtfsID = data[cols.route_id];

		// route_short_name
		if (cols.route_short_name < data.size()) {
			newRoute.routeShortName = data[cols.route_short_name];
		}

		// route_type
		try {
			if (cols.route_type < data.size() && !data[cols.route_type].empty()) {
				newRoute.routeType = std::stoi(std::string(data[cols.route_type]));
			}
		}
		catch (...) {
			newRoute.routeType = -1;
		}

		// route_color
		if (cols.route_color < data.size() && !data[cols.route_color].empty()) {
			newRoute.routeColor = std::string(data[cols.route_color]);
		}
		else {
			newRoute.routeColor = "FFFFFF"; // Default fallback
		}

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

	struct CalendarColumns {
		int service_id = -1;
		int monday = -1, tuesday = -1, wednesday = -1, thursday = -1;
		int friday = -1, saturday = -1, sunday = -1;
		int start_date = -1;
		int end_date = -1;
	};

	std::ifstream calendarStream(calendarFilePath);

	//Check if file opened successfully
	if (!calendarStream.is_open()) {
		std::cout << "Error: Could not open calendar.txt at " << calendarFilePath << std::endl;
		return false;
	}

	std::string line;

	//Read header line, if file is empty, return error
	if (!std::getline(calendarStream, line)) {
		return false;
	}

	//Parse the header names to work with
	auto headers = Parser::parseCsvLine(line);
	CalendarColumns cols;

	for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
		if (headers[i] == "service_id") cols.service_id = i;
		else if (headers[i] == "monday") cols.monday = i;
		else if (headers[i] == "tuesday") cols.tuesday = i;
		else if (headers[i] == "wednesday") cols.wednesday = i;
		else if (headers[i] == "thursday") cols.thursday = i;
		else if (headers[i] == "friday") cols.friday = i;
		else if (headers[i] == "saturday") cols.saturday = i;
		else if (headers[i] == "sunday") cols.sunday = i;
		else if (headers[i] == "start_date") cols.start_date = i;
		else if (headers[i] == "end_date") cols.end_date = i;
	}

	//Each line is a separate service calendar
	while (getline(calendarStream, line)) {
		if (line.empty()) continue;

		auto data = Parser::parseCsvLine(line);
		if (data.empty()) continue;

		serviceCalendar newService;

		// service_id
		if (cols.service_id >= data.size() || data[cols.service_id].empty()) continue;
		newService.serviceGtfsId = data[cols.service_id];

		// Days of the week
		int dayCols[7] = { cols.monday, cols.tuesday, cols.wednesday, cols.thursday, cols.friday, cols.saturday, cols.sunday };
		for (int i = 0; i < 7; i++) {
			if (dayCols[i] != -1 && dayCols[i] < data.size()) {
				newService.days[i] = (data[dayCols[i]] == "1");
			}
		}

		// start_date
		try {
			if (cols.start_date < data.size() && !data[cols.start_date].empty()) {
				newService.startDate = std::stoi(std::string(data[cols.start_date]));
			}
		}
		catch (...) { return false; } // Fatal calendar error

		// end_date
		try {
			if (cols.end_date < data.size() && !data[cols.end_date].empty()) {
				newService.endDate = std::stoi(std::string(data[cols.end_date]));
			}
		}
		catch (...) { return false; } // Fatal calendar error

		//Append it to the rest of calendars
		newService.internalServiceID = static_cast<int>(calendarVector.size());
		calendarGtfsToInternal[newService.serviceGtfsId] = newService.internalServiceID;

		calendarVector.push_back(newService);
	}
	calendarExceptions.resize(calendarVector.size());

	//Everything is alright 
	return true;
}

bool TransitManager::loadCalendarDates(const std::filesystem::path& calendarDatesPath) {
	//Struct to save the data columns
	struct DateColumns {
		int service_id = -1;
		int date = -1;
		int exception_type = -1;
	};

	std::ifstream datesStream(calendarDatesPath);

	if (!datesStream.is_open()) {
		std::cout << "Error: Could not open calendar_dates.txt at " << calendarDatesPath << std::endl;
		return false;
	}

	std::string line;
	Parser parser;

	//Skip header, if empty, throw error
	if (!std::getline(datesStream, line)) return false;

	//Parse the header names to work with
	auto headers = parser.parseCsvLine(line);
	DateColumns cols;

	for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
		if (headers[i] == "service_id") cols.service_id = i;
		else if (headers[i] == "date") cols.date = i;
		else if (headers[i] == "exception_type") cols.exception_type = i;
	}

	while (std::getline(datesStream, line)) {
		if (line.empty()) continue;

		auto data = parser.parseCsvLine(line);
		if (data.empty()) continue;

		//service_id
		if (cols.service_id >= data.size() || data[cols.service_id].empty()) continue;
		std::string serviceGtfsId(data[cols.service_id]);

		//Find internalService ID
		int internalServiceID = getServiceInternalID(serviceGtfsId);
		if (internalServiceID == -1) continue;

		//Create the exception
		serviceException newException;
		try {
			if (cols.date < data.size() && !data[cols.date].empty()) {
				newException.exceptionDate = std::stoi(std::string(data[cols.date]));
			}
			if (cols.exception_type < data.size() && !data[cols.exception_type].empty()) {
				newException.exceptionType = std::stoi(std::string(data[cols.exception_type]));
			}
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
	//Struct to save the data columns
	struct TripColumns {
		int route_id = -1;
		int service_id = -1;
		int trip_id = -1;
		int trip_headsign = -1;
	};

	std::ifstream tripsStream(tripsFilePath);

	if (!tripsStream.is_open()) {
		std::cout << "Error: Could not open trips.txt at " << tripsFilePath << std::endl;
		return false;
	}

	std::string line;

	//Skip header, if empty, throw error
	if (!std::getline(tripsStream, line)) return false;

	//Parse the header names to work with
	auto headers = Parser::parseCsvLine(line);
	TripColumns cols;

	for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
		if (headers[i] == "route_id") cols.route_id = i;
		else if (headers[i] == "service_id") cols.service_id = i;
		else if (headers[i] == "trip_id") cols.trip_id = i;
		else if (headers[i] == "trip_headsign") cols.trip_headsign = i;
	}

	//There are roughly 86000 trips in the file 
	tripsVector.reserve(vectorSizes.expectedTrips);
	tripGtfsToInternal.reserve(vectorSizes.expectedTrips);

	std::string tempRouteId;
	std::string tempServiceId;

	while (std::getline(tripsStream, line)) {
		if (line.empty()) continue;

		auto data = Parser::parseCsvLine(line);
		if (data.empty()) continue;

		// Ensure mandatory columns exist in this row
		if (cols.route_id >= data.size() || data[cols.route_id].empty() ||
			cols.service_id >= data.size() || data[cols.service_id].empty() ||
			cols.trip_id >= data.size() || data[cols.trip_id].empty()) {
			continue;
		}

		tempRouteId = data[cols.route_id];
		tempServiceId = data[cols.service_id];

		int intRouteId = getRouteInternalID(tempRouteId);
		int intServiceId = getServiceInternalID(tempServiceId);

		// If either the route or the service doesn't exist, this trip is invalid
		if (intRouteId == -1 || intServiceId == -1) continue;

		Trip newTrip;
		newTrip.routeId = intRouteId;
		newTrip.serviceId = intServiceId;
		newTrip.tripGtfs = data[cols.trip_id];

		// Headsign (Destination string)
		if (cols.trip_headsign < data.size() && !data[cols.trip_headsign].empty()) {
			newTrip.headsign = data[cols.trip_headsign];
		}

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

bool TransitManager::loadConnections(const std::filesystem::path& connectionsFile, StopManager& sm) {
	//Struct to save the data columns
	struct StopTimeColumns {
		int trip_id = -1;
		int arrival_time = -1;
		int departure_time = -1;
		int stop_id = -1;
		int pickup_type = -1;
		int drop_off_type = -1;
	};

	std::ifstream connStream(connectionsFile);

	if (!connStream.is_open()) {
		std::cout << "Error: Could not open stop_times.txt at " << connectionsFile << std::endl;
		return false;
	}

	std::string line;

	//Read Header
	if (!std::getline(connStream, line)) return false;

	//Parse the header names to work with
	auto headers = Parser::parseCsvLine(line);
	StopTimeColumns cols;

	for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
		if (headers[i] == "trip_id") cols.trip_id = i;
		else if (headers[i] == "arrival_time") cols.arrival_time = i;
		else if (headers[i] == "departure_time") cols.departure_time = i;
		else if (headers[i] == "stop_id") cols.stop_id = i;
		else if (headers[i] == "pickup_type") cols.pickup_type = i;
		else if (headers[i] == "drop_off_type") cols.drop_off_type = i;
	}

	int currentTripInternalId = -1;
	int lastStopInternal = -1;
	int lastDepartureTime = -1;

	//The file has ~1.6M lines
	connectionsVector.reserve(vectorSizes.expectedConnections);

	//Loading line by line, connection is between two lines itself (skipping technical points)
	while (std::getline(connStream, line)) {
		if (line.empty()) continue;

		auto data = Parser::parseCsvLine(line);
		if (data.empty()) continue;

		// Ensure mandatory columns exist in this row
		if (cols.trip_id >= data.size() || data[cols.trip_id].empty() ||
			cols.arrival_time >= data.size() || data[cols.arrival_time].empty() ||
			cols.departure_time >= data.size() || data[cols.departure_time].empty() ||
			cols.stop_id >= data.size() || data[cols.stop_id].empty()) {
			continue;
		}

		int thisLineTripId = getTripInternalID(std::string(data[cols.trip_id]));
		if (thisLineTripId == -1) continue;

		//Trip changed, we are on a new one, reset current, there in no last
		if (thisLineTripId != currentTripInternalId) {
			currentTripInternalId = thisLineTripId;
			lastStopInternal = -1;
		}

		int arrTime = GTFSTimeToSecFast(data[cols.arrival_time]);
		int depTime = GTFSTimeToSecFast(data[cols.departure_time]);
		int stopIdx = sm.getInternalID(std::string(data[cols.stop_id]));

		if (stopIdx < 0) continue; // -1 or -2 means invalid/missing stop, skip it

		//Safely check if we can pick up / drop off
		bool canPickup = true;
		if (cols.pickup_type < data.size() && data[cols.pickup_type] == "1") {
			canPickup = false;
		}

		bool canDropOff = true;
		if (cols.drop_off_type < data.size() && data[cols.drop_off_type] == "1") {
			canDropOff = false;
		}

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
