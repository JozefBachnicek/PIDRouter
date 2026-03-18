#include "router.h"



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
std::vector<connection> Router::connectionScan(
    int depTime, int depStopID, int arrStopID, int userTransferCount) {

    int INF = 1e8;
    int maxTransferCount = (userTransferCount < TRANSFER_DEFAULT) ? (userTransferCount) : (TRANSFER_DEFAULT);
    int stopOptions = maxTransferCount + 1;

    //Reset and prepare vectors for this specific search
    stopArTime.assign(stopOptions* stopCount, INF);
    stopArConn.assign(stopOptions* stopCount, -1);
    tripsBoarded.assign(tripCount, INF);

    std::vector<connection> resultJourney;

    try {
        //Init at the start stop
        stopArTime[(depStopID * stopOptions) + 0] = depTime;

        //The CSA itself
        for (int i = 0; i < connectionsVector.size(); ++i) {
            //Current connection
            const auto& conn = connectionsVector[i];

            //Skip all the way to the start querry
            if (conn.departureTime < depTime) continue;

            // Diagnostic check: Are the GTFS IDs somehow larger than our sizes?
            if (conn.tripID >= tripCount || conn.arrivalStopID >= stopCount || conn.departureStopID >= stopCount) {
                std::cout << "\n[DATA CORRUPTION CAUGHT] Connection " << i
                    << " has TripID: " << conn.tripID << " (Max: " << tripCount
                    << "), ArrID: " << conn.arrivalStopID << " (Max: " << stopCount << ")\n";
                continue; // Skip the bad data so we don't crash
            }

            //Number of transfers for the current tested connection
            int currentTripT = tripsBoarded[conn.tripID];

            if (currentTripT <= maxTransferCount) {
            //We can board the connection with no change to transf. count
                int arrivalIdx = conn.arrivalStopID * stopOptions + currentTripT;
                if (conn.arrivalTime < stopArTime[arrivalIdx]){
                    stopArTime[arrivalIdx] = conn.arrivalTime;
                    stopArConn[arrivalIdx] = i;
                }
            }

            int transferPenalty = 120;
            for (int k = 0; k < maxTransferCount; k++) {
                int depIdx = conn.departureStopID * stopOptions + k;
                int arrivalAtDep = stopArTime[depIdx];

                if (arrivalAtDep + transferPenalty <= conn.departureTime) {
                    int newTransferC = k + 1;

                    if (newTransferC < tripsBoarded[conn.tripID]) {
                        tripsBoarded[conn.tripID] = newTransferC;
                    }

                    int arrIdx = conn.arrivalStopID * stopOptions + newTransferC;
                    if (conn.arrivalTime < stopArTime[arrIdx]) {
                        stopArTime[arrIdx] = conn.arrivalTime;
                        stopArConn[arrIdx] = i;
                    }
                }
            }
        }

        // Select Best Arrival
        int bestTime = INF;
        int bestTransferK = -1;
        for (int k = 0; k <= maxTransferCount; k++) {
            int currStopInd = arrStopID * stopOptions + k;
            if (stopArTime[currStopInd] < bestTime) {
                bestTime = stopArTime[currStopInd];
                bestTransferK = k;
            }
        }

        if (bestTime == INF) return resultJourney;

        // Backtracking
        int currentStop = arrStopID;
        int currentK = bestTransferK;

        while (currentStop != depStopID) {
            int currentIdx = (currentStop * stopOptions) + currentK;
            int connIdx = stopArConn[currentIdx];

            if (connIdx == -1) break;

            const auto& c = connectionsVector[connIdx];
            resultJourney.push_back(c);

            int prevStop = c.departureStopID;

            if (resultJourney.size() > 1) {
                const auto& nextSegmentInPath = resultJourney[resultJourney.size() - 2];

                if (c.tripID == nextSegmentInPath.tripID) {
                    //Stay-on logic
                }
                else {
                    if (currentK > 0) currentK--;
                }
            }
            currentStop = prevStop;
        }

        std::reverse(resultJourney.begin(), resultJourney.end());
        return resultJourney;

    }
    catch (const std::out_of_range& e) {
        // THIS WILL CATCH THE EXACT CRASH POINT
        std::cerr << "\n[CRITICAL ERROR] std::out_of_range CAUGHT in connectionScan!" << std::endl;
        std::cerr << "Exception Message: " << e.what() << std::endl;
        std::cerr << "Sizes -> stopCount: " << stopCount
            << " | tripCount: " << tripCount
            << " | stopOptions: " << stopOptions << std::endl;
        return resultJourney; // Return empty route safely instead of crashing
    }
}


    
	