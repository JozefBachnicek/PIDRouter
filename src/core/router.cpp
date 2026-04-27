#include "router.h"


std::vector<JourneyLeg> Router::routerQuerry(const JourneyQuerry & querry) {

    std::vector<connection> connVector = connectionScan(querry);

    auto querryResult = humanizeSearchResult(connVector);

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

            //Get the journey Time in minutes
            currLeg.journeyTime = (currLeg.arrTime - currLeg.depTime) / 60;
            currLeg.routeColor = tm.getRouteVector()[tm.getTrip(currLeg.tripID).routeId].routeColor;
            currLeg.headsign = tm.getTrip(currLeg.tripID).headsign;
            //Save the finished leg to our list
            result.push_back(currLeg);

            currLeg = initJourneyLeg(conn);
        }

        //Move the arrival info further down the road

        //Safely handle arrival stop
        if (!sm.isValidInternalID(conn.arrivalStopID)) {
            currLeg.arrStopName = "Unknown stop (index oor at humanizing result)";
            currLeg.arrPlatformName = "";
        }
        else {
            currLeg.arrStopName = sm.getStop(conn.arrivalStopID).commonName;
        }

        currLeg.arrPlatformName = sm.getStop(conn.arrivalStopID).platformCode;
        currLeg.arrTime = conn.arrivalTime;
        currLeg.arrTimeString = intToHumanTime(conn.arrivalTime);
        currLeg.stopCount++;
    }
    //Get the final journey Time in minutes
    currLeg.journeyTime = (currLeg.arrTime - currLeg.depTime) / 60;

    //Final append
    currLeg.routeColor = tm.getRouteVector()[tm.getTrip(currLeg.tripID).routeId].routeColor;
    currLeg.headsign = tm.getTrip(currLeg.tripID).headsign;
    result.push_back(currLeg);

    return result;
}

JourneyLeg Router::initJourneyLeg(connection conn) {
    JourneyLeg currentLeg;
    
    //Journey departure setup
    
    if (sm.isValidInternalID(conn.departureStopID)) {
        currentLeg.depStopName = sm.getStop(conn.departureStopID).commonName;
        currentLeg.depPlatformName = sm.getStop(conn.departureStopID).platformCode;
    }
    else { currentLeg.depStopName = "<unknown>"; currentLeg.depPlatformName = ""; }
    currentLeg.depTime = conn.departureTime;
    currentLeg.depTimeString = intToHumanTime(conn.departureTime);
    
    //arrival stuff
    if (sm.isValidInternalID(conn.arrivalStopID)) {
        currentLeg.arrStopName = sm.getStop(conn.arrivalStopID).commonName;
        currentLeg.arrPlatformName = sm.getStop(conn.arrivalStopID).platformCode;
    }
    currentLeg.arrTime = conn.arrivalTime;
    currentLeg.arrTimeString = intToHumanTime(conn.arrivalTime);

    //General stuff
    int routeId = tm.getTrip(conn.tripID).routeId;
    currentLeg.lineName = tm.getRoute(routeId).routeShortName;

    currentLeg.stopCount = 0;
    currentLeg.tripID = conn.tripID;

    return currentLeg;

 }

std::vector<bool> Router::generateActiveTrips(int dayOfWeek, int userDate) {
    std::vector<bool> tripsActive(tripCount, false);

    for (int tripID = 0; tripID < tripCount; ++tripID) {
        int serviceID = tm.getTrip(tripID).serviceId;

        //Skip if the service id is invalid
        if (serviceID < 0 || serviceID >= tm.getCalendarVectorSize()) continue;

        const auto& calendar = tm.getService(serviceID);
        bool isRunning = false;

        //Check basic calendar rules
        if (userDate >= calendar.startDate && userDate <= calendar.endDate) {
            if (calendar.days[dayOfWeek]) {
                isRunning = true;
            }
        }

        //For the service exception, check exceptions for each calendar entry
        if (serviceID < tm.getCalendarExceptionsSize()) {
            for (const auto& exc : tm.getExceptionsForService(serviceID)) {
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

std::vector<connection> Router::connectionScan(const JourneyQuerry & querry) {
    //Extract variables from the Journeyquerry
    int depHour = querry.depTimeHour;
    int depMin = querry.depTimeMin;
    int depSec = querry.depTimeSec;
    int depStopID = querry.departureStopID;
    int arrStopID = querry.arrivalStopID;
    int userTransferCount = querry.maxTransfers;

    int depTime = depHour * 3600 + depMin * 60 + depSec;
    int depDateToday = querry.depDate;
    int dayOfWeekToday = getDayOfWeek(depDateToday);

    //Calculated the day before stats
    int depDateYest = getYesterdayDate(depDateToday);
    int dayOfWeekYest = getDayOfWeek(depDateYest);

    //Generate active trips for each day
    std::vector<bool> tripsActiveToday = generateActiveTrips(dayOfWeekToday, depDateToday);
    std::vector<bool> tripsActiveYest = generateActiveTrips(dayOfWeekYest, depDateYest);

    //Upper bound for transfer count (either user or our limit)
    int maxTransferCount = (userTransferCount < TRANSFER_DEFAULT) ? (userTransferCount) : (TRANSFER_DEFAULT);
    
    int maxLegs = maxTransferCount + 1; //Legs - vehicles used in the journey
    
    //All transfer counts + 1 (0 transfers) - 0 transfers, eg. starting point is possible
    int stopOptions = maxLegs + 1;

    //Reset and prepare vectors for this specific search
    stopArTime.assign(stopCount * stopOptions, INF);
    stopArConn.assign(stopCount * stopOptions, -1);

    int transferPenalty = TRANSFER_PEN_DEFAULT;

    //We need to see how many trips we needed to board for busses for both dates
    std::vector<int> tripsBoardedYest(tripCount, INF);
    std::vector<int> tripsBoardedToday(tripCount, INF);

    //The final result will be here
    std::vector<connection> resultJourney;

    auto& conns = tm.getConnectionsVector(); 
    int connCount = static_cast<int>(conns.size());

    //Early return if dep/arr stops are invalid
    if (!sm.isValidInternalID(depStopID) || !sm.isValidInternalID(arrStopID)) {
        std::cerr << "[connectionScan]: invalid departure/arrival stop ID(s): "
            << depStopID << " / " << arrStopID << std::endl;
        return {};
    }

    //If user is searching at night, prepare everything so it can load both days (0AM to 4AM are yesterday)
    bool isNightTimeSearch = (depHour < 6);  //Last night line terminate at ~4:30 acc. to pid, so 5:59 is a genenrous "just to be sure"

    //If at night, shift dep time by 1 day forward
    int shiftToday = isNightTimeSearch ? 86400 : 0;
    int userGivenTime = depTime + shiftToday;

    //Prepare indexes for searches
    int ptrYest = isNightTimeSearch ? 0 : connCount; //Skip yesterday if i dont need it
    int ptrToday = 0;

    //Move the indexes intil they are at the user given time
    if (isNightTimeSearch) {
        while (ptrYest < connCount && conns[ptrYest].departureTime < userGivenTime) {
            ptrYest++; 
        }
    }
    while (ptrToday < connCount && (conns[ptrToday].departureTime + shiftToday) < userGivenTime) {
        ptrToday++;
    }

    //arr/depId were checked for validity
    int startNode = sm.getStop(depStopID).nodeID;
    int endNode = sm.getStop(arrStopID).nodeID;

    //Initialize arrival time for all thh platforms user can be at (he gives only stop, not platform)
    for (int platformId : sm.getNodeToPlatforms()[startNode]) {
        stopArTime[platformId * stopOptions + 0] = userGivenTime - TRANSFER_PEN_DEFAULT; //first connection has the penalty
    }

    //To avoid ugly crashes due to index out of range, which I spent a bit debugging, entire CSA is in try/catch, it shouldnt hit catch at all
    try {
        //The CSA itself

        //While I have connections from yesterday or today available
        while ((ptrYest < connCount) || (ptrToday < connCount)) {
            bool useYesterday = false;

            if (ptrYest == connCount) {
                //We have to use today
                useYesterday = false; 
            } 
            else if (ptrToday == connCount) {
                //We have to use yesterday
                useYesterday = true;
            }
            else {
                int timeYest = conns[ptrYest].departureTime;
                int timeToday = conns[ptrToday].departureTime + shiftToday;
                if (timeYest <= timeToday) useYesterday = true;
            }

            //select current connection
            connection conn;
            bool isActive = false;
            int virtualConnIndex = -1;  //Stores the index normallly for yesterday, adds conncount for today
            int* tripsBoardedRef = nullptr;
            if (useYesterday) {
                //Use the connection for yesterday
                conn = conns[ptrYest];
                isActive = tripsActiveYest[conn.tripID];
                virtualConnIndex = ptrYest; //Normal index
                tripsBoardedRef = &tripsBoardedYest[conn.tripID]; //to avoind copying
                ptrYest++;
            }
            else {
                //Use the conneciton for today
                conn = conns[ptrToday];
                conn.departureTime += shiftToday; // Shift the time forward 24h
                conn.arrivalTime += shiftToday;
                isActive = tripsActiveToday[conn.tripID];
                virtualConnIndex = ptrToday + (isNightTimeSearch ? connCount : 0); // Flag it as a Today connection
                tripsBoardedRef = &tripsBoardedToday[conn.tripID];
                ptrToday++;
            }
            
            

            //If the trip isnt running, skip it
            if (!isActive) continue;

            //If connection is too soon, just skip it
            if (conn.departureTime < userGivenTime) continue;

            //Check for bad data
            if (conn.tripID >= tripCount || conn.arrivalStopID >= stopCount || conn.departureStopID >= stopCount) {

                continue; // Skip the bad data so we don't crash
            }


            //Number of transfers to reach the current tested connection
            int currTripTransferCount = *tripsBoardedRef;

            //Default value, if trip wasnt boarded is INF, so if it is larger, we didnt reach the connection
            if (currTripTransferCount <= maxLegs) {
                //We can board the connection with no change to transf. count

                //Can we reach the arrival platform sooner than before? (eg. does it makes sense to board this)
                if (conn.arrivalTime < stopArTime[conn.arrivalStopID * stopOptions + currTripTransferCount]) {
                    //Update arrival time and the connection we arrived by
                    stopArTime[conn.arrivalStopID * stopOptions +currTripTransferCount] = conn.arrivalTime;
                    stopArConn[conn.arrivalStopID * stopOptions + currTripTransferCount] = virtualConnIndex;
                }
            }

            //At departure stop of conn, can we tranfer to this trip?
            
            //For now, use only the transferpenalty constant as a metric
            
            //Later, in transfers.txt is a better value for some stations to extract
            //Later, some estimate can be made whether we are on the same platform etc. etc.
            //Far later, pathways.txt can be used for metro stations

            //We check every transfer count we can be in
            int depNode = sm.getStop(conn.departureStopID).nodeID; //Node id of the conn departure platform
            //Check all transfer counts
            for (int tCount = 0; tCount < maxLegs; tCount++) {
                
                int newTransferCount = tCount + 1;
                bool canBoard = false;

                if (depNode != -1) {
                    //Check each platform of the departure stop, if we are there soon enough
                    for (int platformID : sm.getNodeToPlatforms()[depNode]) {
                        int arrivalAtHubPlatform = stopArTime[platformID * stopOptions + tCount];
                        
                        if (arrivalAtHubPlatform == INF) continue; //Surely cant board, we arent there 
                        
                        if (arrivalAtHubPlatform + transferPenalty <= conn.departureTime) {
                            canBoard = true;
                            break; //We found a way to catch this connection
                        }
                    }
                }
                else {
                    continue; //Every valid platform should have a nodeID
                }

                if (canBoard) {
                    int newTransferC = tCount + 1; //Add the new transfer

                    if (newTransferC < *tripsBoardedRef) {
                        //If we improved the transfer count to get to the trip
                        *tripsBoardedRef = newTransferC;
                    }
                    currTripTransferCount = newTransferC;
                    //We update the arrival stop (if needed)
                    if (conn.arrivalTime < stopArTime[conn.arrivalStopID * stopOptions + newTransferC]) {
                        stopArTime[conn.arrivalStopID * stopOptions + newTransferC] = conn.arrivalTime;
                        stopArConn[conn.arrivalStopID * stopOptions + newTransferC] = virtualConnIndex;
                    }
                }

            }
        }

        //Select the best arrival to any platform of the stop
        int bestTime = INF;
        int bestTransferK = -1;
        int bestPlatform = -1;
        //Check every platform at the destination
        for (int platformID : sm.getNodeToPlatforms()[endNode]) {
            for (int tCount = 0; tCount <= maxLegs; tCount++) {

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
            if (sm.getStop(currentStop).nodeID == sm.getStop(depStopID).nodeID) {
                break; //Reached the start, backtrack finished
            }

            //Get conn that brought us to the end stop
            int connIndex = stopArConn[currentStop * stopOptions + currentK];
            if (connIndex == -1) break;

            //If is is above shifted, get the original one for indexing
            bool isShiftedToday = (connIndex >= connCount);
            int fixedConnIndex = isShiftedToday ? (connIndex - connCount) : connIndex;

            int currentTrip = connectionsVector[fixedConnIndex].tripID;
            int stepConnIndex = connIndex;

            //Trace the trip backwards, until we know we had to transfer 
            while (true) {
                //Get the actual index of the connection in the vector, not the shifted one
                bool stepIsShifted = (stepConnIndex >= connCount);
                int actualIndex = stepIsShifted ? (stepConnIndex - connCount) : stepConnIndex;

                connection c = connectionsVector[actualIndex];
                connection unshiftedC = c; //Saving the original for UI 

                if (stepIsShifted) {
                    //If the conneciton was shifted, then fix it 
                    c.departureTime += shiftToday;
                    c.arrivalTime += shiftToday;
                }

                resultJourney.push_back(unshiftedC);

                int prevStop = c.departureStopID;
                bool boardedHere = false;

                //Did we transfer onto this trip at prevStop?
                if (currentK > 0) {
                    int prevNode = sm.getStop(prevStop).nodeID;
                    for (int platformID : sm.getNodeToPlatforms()[prevNode]) {
                        //If we arrived here earlier than the departure of the trip
                        if (stopArTime[platformID * stopOptions + (currentK - 1)] + transferPenalty <= c.departureTime) {
                            //then we transfered and adjust accordingly
                            currentK--;
                            currentStop = platformID;
                            boardedHere = true;
                            break;
                            
                        }
                    }
                }
                else {
                    //If we started at the stop there, check if we are where we should start
                    if (sm.getStop(prevStop).nodeID == sm.getStop(depStopID).nodeID) {
                        currentStop = prevStop;
                        boardedHere = true;
                    }
                }

                if (boardedHere) {
                    break; //Break to outer loop - we found the transfer point 
                }

                //We must have stayed at the trip
                bool foundPrevLeg = false;

                //Iterating backwards following the trip
                for (int j = actualIndex - 1; j >= 0; --j) {
                    if (connectionsVector[j].tripID == currentTrip) {

                        //Sanity time check
                        if (connectionsVector[j].arrivalTime <= unshiftedC.departureTime) {
                            stepConnIndex = j + (stepIsShifted ? connCount : 0);
                            foundPrevLeg = true;
                            break;
                        }
                    }
                }

                //We havent found anything, backtracking failed
                if (!foundPrevLeg) {
                    std::cerr << "[connectionScan] Backtracking failed: trip=" << currentTrip
                        << " stepConnIdx=" << stepConnIndex << " prevStop=" << prevStop << std::endl;
                    return std::vector<connection>();
                }
            }

            if (resultJourney.size() > 1000) break; //For safety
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





    
	