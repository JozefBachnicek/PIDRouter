#include "router.h"


std::vector<JourneyLeg> Router::routerQuerry(const JourneyQuerry & querry) {

    std::vector<connection> connVector = connectionScan(querry);

    std::vector querryResult = humanizeSearchResult(connVector);

    return querryResult;
}

std::vector<JourneyLeg> Router::humanizeSearchResult(const std::vector<connection>& connVector) {
    std::vector<JourneyLeg> result;

    if (connVector.empty()) {
        return result;
    }

    //Init the first leg
    connection conn = connVector[0];
    JourneyLeg currLeg = initJourneyLeg(conn);

    for (auto it = connVector.begin(); it != connVector.end(); ++it) {
        const connection conn = *it;

        //Did the user transfer to a new vehicle?
        if (conn.tripID != currLeg.tripID) {

            //Save the finished leg to our list
            result.push_back(currLeg);

            currLeg = initJourneyLeg(conn);
        }

        //Move the arrival info further down the road

        //Safely handle arrival stop
        if (!sm.isValidInternalID(conn.arrivalStopID)) {
            currLeg.arrStopName = "Unknown stop (index oor at humanizing result)";
        }
        else {
            currLeg.arrStopName = sm.stopsVector[conn.arrivalStopID].commonName;
        }

        currLeg.arrTime = conn.arrivalTime;
        currLeg.arrTimeString = intToHumanTime(conn.arrivalTime);
        currLeg.stopCount++;
    }

    result.push_back(currLeg);

    return result;
}

JourneyLeg Router::initJourneyLeg(connection conn) {
    JourneyLeg currentLeg;
    
    //Journey departure setup
    
    if (sm.isValidInternalID(conn.departureStopID)) {
        currentLeg.depStopName = sm.stopsVector[conn.departureStopID].commonName;
        currentLeg.depPlatformName = sm.stopsVector[conn.departureStopID].platformCode;
    }
    else { currentLeg.depStopName = "<unknown>"; currentLeg.depPlatformName = ""; }
    currentLeg.depTime = conn.departureTime;
    currentLeg.depTimeString = intToHumanTime(conn.departureTime);
    
    //arrival stuff
    if (sm.isValidInternalID(conn.arrivalStopID)) {
        currentLeg.arrStopName = sm.stopsVector[conn.arrivalStopID].commonName;
        currentLeg.arrPlatformName = sm.stopsVector[conn.arrivalStopID].platformCode;
    }
    currentLeg.arrTime = conn.arrivalTime;
    currentLeg.arrTimeString = intToHumanTime(conn.arrivalTime);

    //General stuff
    int routeId = cm.tripsVector[conn.tripID].routeId;
    currentLeg.lineName = cm.routeVector[routeId].routeShortName;

    currentLeg.stopCount = 0;
    currentLeg.tripID = conn.tripID;

    return currentLeg;

 }

std::vector<bool> Router::generateActiveTrips(int dayOfWeek, int userDate) {
    std::vector<bool> tripsActive(tripCount, false);

    for (int tripID = 0; tripID < tripCount; ++tripID) {
        int serviceID = cm.tripsVector[tripID].serviceId;

        //Skip if the service id is invalid
        if (serviceID < 0 || serviceID >= cm.calendarVector.size()) continue;

        const auto& calendar = cm.calendarVector[serviceID];
        bool isRunning = false;

        //Check basic calendar rules
        if (userDate >= calendar.startDate && userDate <= calendar.endDate) {
            if (calendar.days[dayOfWeek]) {
                isRunning = true;
            }
        }

        //For the service exception, check exceptions for each calendar entry
        if (serviceID < cm.calendarExceptions.size()) {
            for (const auto& exc : cm.calendarExceptions[serviceID]) {
                if (exc.exceptionDate == userDate) {
                    if (exc.exceptionType == 1) isRunning = true;  //Added
                    if (exc.exceptionType == 2) isRunning = false; //Removed
                    break; //Found the rule for today, stop checking exceptions
                }
            }
        }

        tripsActive[tripID] = isRunning;
    }
    return tripsActive;
}

/*Connection scan algo (with given departure)
	*	For more about algo, see documentation
	* Inputs:	(int) departure time in seconds
	*			(int) internalID of departure stop
	*			(int) internalID of arrival stop
	*			(int) users limit on transfers
	*			- more features possible in the future
	*
		Output:
	*			(vector<connection>) vector of connections from
	*				start to finish
	*/
std::vector<connection> Router::connectionScan(const JourneyQuerry & querry) {
    //Extract variables from the Journeyquerry
    int depHour = querry.depTimeHour;
    int depMin = querry.depTimeMin;
    int depStopID = querry.departureStopID;
    int arrStopID = querry.arrivalStopID;
    int userTransferCount = querry.maxTransfers;

    //For now, this only handles the case of searching from the user time. Handling GTFS stuff (departure at previous day at 25:14:54) will be done later.
    int depTime = depHour * 3600 + depMin * 60;
    int depDate = querry.depDate;
    int dayOfWeekToday = getDayOfWeek(depDate);

    std::vector<bool> tripsActive = generateActiveTrips(dayOfWeekToday, depDate);

    //Upper bound for transfer count (either user or our limit)
    int maxTransferCount = (userTransferCount < TRANSFER_DEFAULT) ? (userTransferCount) : (TRANSFER_DEFAULT);
    //All transfer counts + 1 (0 transfers)
    int stopOptions = maxTransferCount + 1;

    //Reset and prepare vectors for this specific search
    stopArTime.assign(stopCount * stopOptions, INF);
    stopArConn.assign(stopCount * stopOptions, -1);

    tripsBoarded.assign(tripCount, INF);

    //The final result will be here
    std::vector<connection> resultJourney;

    auto& conns = cm.connectionsVector; 
    int connCount = static_cast<int>(conns.size());

    try {
        //Early return if dep/arr stops are invalid
        if (!sm.isValidInternalID(depStopID) || !sm.isValidInternalID(arrStopID)) {
            std::cerr << "[connectionScan]: invalid departure/arrival stop ID(s): "
                << depStopID << " / " << arrStopID << std::endl;
            return {};
        }
        
        //Init all platforms at the start stop
        int startNode = sm.stopsVector[depStopID].nodeID;
        int endNode = sm.stopsVector[arrStopID].nodeID;
        for (int platformId : sm.nodeToPlatforms[startNode]) {
            stopArTime[platformId * stopOptions + 0] = depTime - TRANSFER_PEN_DEFAULT;
        }
       
        //The CSA itself
        for (int i = 0; i < connCount; i++) {
            //Current connection
            const auto& conn = conns[i];

            //If the trip isnt running, skip it
            if (!tripsActive[conn.tripID]) continue;

            //If connection is too soon, just skip it
            if (conn.departureTime < depTime) continue;

            // Some ai stuff for debug 
            // Diagnostic check: Are the GTFS IDs somehow larger than our sizes?
            if (conn.tripID >= tripCount || conn.arrivalStopID >= stopCount || conn.departureStopID >= stopCount) {
                std::cout << "\n[DATA CORRUPTION CAUGHT] Connection " << i
                    << " has TripID: " << conn.tripID << " (Max: " << tripCount
                    << "), ArrID: " << conn.arrivalStopID << " (Max: " << stopCount << ")\n";
                continue; // Skip the bad data so we don't crash
            }


            //Number of transfers to reach the current tested connection
            int currTripTransferCount = tripsBoarded[conn.tripID];

            //Default value, if trip wasnt boarded is INF
            if (currTripTransferCount <= maxTransferCount) {
            //We can board the connection with no change to transf. count

                //Can we reach the arrival platform sooner than before?
                if (conn.arrivalTime < stopArTime[conn.arrivalStopID * stopOptions + currTripTransferCount]) {
                    //Update arrival time and the connection we arrived by
                    stopArTime[conn.arrivalStopID * stopOptions +currTripTransferCount] = conn.arrivalTime;
                    stopArConn[conn.arrivalStopID * stopOptions + currTripTransferCount] = i;
                }
            }

            //At departure stop, can we tranfer to this trip?
            //For now, use only this constant
            //int transferPenalty = 120;
            
            //Later, in transfers.txt is a better value for some stations to extract
            //Later, some estimate can be made whether we are on the same platform etc. etc.
            //Far later, pathways.txt can be used for metro stations

            //We check every transfer count we can be in
            
            int depNode = sm.stopsVector[conn.departureStopID].nodeID;
            for (int tCount = 0; tCount < maxTransferCount; tCount++) {
                
                int newTransferCount = tCount + 1;
                
                bool canBoard = false;

                if (depNode != -1) {
                    for (int platformID : sm.nodeToPlatforms[depNode]) {
                        int arrivalAtHubPlatform = stopArTime[platformID * stopOptions + tCount];
                        
                        if (arrivalAtHubPlatform == INF) continue; //Surely cant board 
                        
                        if (arrivalAtHubPlatform + TRANSFER_PEN_DEFAULT <= conn.departureTime) {
                            canBoard = true;
                            break; //We found a way to catch this connection
                        }
                    }
                }
                else {
                    if (stopArTime[conn.departureStopID * stopOptions + tCount] + TRANSFER_PEN_DEFAULT <= conn.departureTime) {
                        canBoard = true;
                    }
                }

                if (canBoard) {
                    int newTransferC = tCount + 1; //Add the new transfer

                    if (newTransferC < tripsBoarded[conn.tripID]) {
                        //If we improved the transfer count to get to the trip
                        tripsBoarded[conn.tripID] = newTransferC;
                    }
                    currTripTransferCount = newTransferC;
                    //We update the arrival stop (if needed)
                    if (conn.arrivalTime < stopArTime[conn.arrivalStopID * stopOptions + newTransferC]) {
                        stopArTime[conn.arrivalStopID * stopOptions + newTransferC] = conn.arrivalTime;
                        stopArConn[conn.arrivalStopID * stopOptions + newTransferC] = i;
                    }
                }

            }
        }

        //Select the best arrival to any platform of the stop
        int bestTime = INF;
        int bestTransferK = -1;
        int bestPlatform = -1;
        //Check every platform at the destination
        for (int platformID : sm.nodeToPlatforms[endNode]) {
            for (int tCount = 0; tCount <= maxTransferCount; tCount++) {

                int arrivalTime = stopArTime[platformID * stopOptions + tCount];

                //If it is strictly faster, take it
                if (arrivalTime < bestTime) {
                    bestTime = arrivalTime;
                    bestTransferK = tCount;
                    bestPlatform = platformID;
                }
                //If it is exactly as fast, take the lower transfer count
                else if (arrivalTime == bestTime && arrivalTime != INF) {
                    if (tCount < bestTransferK) {
                        bestTransferK = tCount;
                        bestPlatform = platformID;
                    }
                }
            }
        }


        //Nothing was found, no way to get from A to B, return empty
        if (bestTime == INF) {
            std::cout << "Nothing was found" <<std::endl;
            return resultJourney;
        }

        //-------------- Backtracking result journey ----------------

        int currentStop = bestPlatform;
        int currentK = bestTransferK;

        while (true) {
            //If we reached the starting node, we are done
            if (sm.stopsVector[currentStop].nodeID == sm.stopsVector[depStopID].nodeID) {
                break;
            }

            int connIdx = stopArConn[currentStop * stopOptions + currentK];
            if (connIdx == -1) break;

            int currentTrip = connectionsVector[connIdx].tripID;
            int stepConnIdx = connIdx;

            //Trace the trip backwards, until we know we had to transfer 
            while (true) {
                const auto& c = connectionsVector[stepConnIdx];
                resultJourney.push_back(c);

                int prevStop = c.departureStopID;
                bool boardedHere = false;

                // Did we transfer onto this trip at prevStop?
                if (currentK > 0) {
                    int prevNode = sm.stopsVector[prevStop].nodeID;
                    for (int platformID : sm.nodeToPlatforms[prevNode]) {
                        //If we arrived here earlier than the departure of the trip
                        if (stopArTime[platformID * stopOptions + (currentK - 1)] + TRANSFER_PEN_DEFAULT <= c.departureTime) {
                            currentK--;
                            currentStop = platformID;
                            boardedHere = true;
                            break;
                        }
                    }
                }
                else {
                    //If we sstarted the stop there
                    if (sm.stopsVector[prevStop].nodeID == sm.stopsVector[depStopID].nodeID) {
                        currentStop = prevStop;
                        boardedHere = true;
                    }
                }

                if (boardedHere) {
                    break; //Break to outer loop
                }

                //We must have stayed at the trip
                bool foundPrevLeg = false;
                //Iterating backwards in connections until we find next with the same tripID
                for (int j = stepConnIdx - 1; j >= 0; --j) {
                    if (connectionsVector[j].tripID == currentTrip && connectionsVector[j].arrivalStopID == prevStop) {
                        stepConnIdx = j;
                        foundPrevLeg = true;
                        break;
                    }
                }

                if (!foundPrevLeg) {
                    currentStop = prevStop; //Failsafe for corrupted GTFS data
                    break;
                }
            }

            if (resultJourney.size() > 1000) break; //Safety
        }

        std::reverse(resultJourney.begin(), resultJourney.end()); //Un-backtrack the journey
        return resultJourney;

    }
    catch (const std::out_of_range& e) {
        //Some ai made debugging (had issues with ugly crashes)
        // THIS WILL CATCH THE EXACT CRASH POINT
        std::cerr << "\n[CRITICAL ERROR] std::out_of_range CAUGHT in connectionScan!" << std::endl;
        std::cerr << "Exception Message: " << e.what() << std::endl;
        std::cerr << "Sizes -> stopCount: " << stopCount
            << " | tripCount: " << tripCount
            << " | stopOptions: " << stopOptions << std::endl;
        return resultJourney; // Return empty route safely instead of crashing
    }
}





    
	