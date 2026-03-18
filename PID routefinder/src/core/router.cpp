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

    // Reset and prepare vectors for this specific search
    stopArTime.assign(stopOptions* stopCount, INF);
    stopArConn.assign(stopOptions* stopCount, -1);
    tripsBoarded.assign(tripCount, INF);

    //Initialize, we are at depStop at depTime at 0 transfers
    stopArTime[(depStopID * stopOptions) + 0] = depTime;

    //The algo loop itself 
    for (int i = 0; i < connectionsVector.size(); ++i) {
        //Current connection
        const auto& conn = connectionsVector[i];

        //Skip all the way to the start
        if (conn.departureTime < depTime) continue;

        
        //Number of transfers for the current tested connection
        int currentTripT = tripsBoarded[conn.tripID];
        
        
        if (currentTripT <= maxTransferCount) {
            //We can board the connection with no input to transf. count
            int arrivalIdx = conn.arrivalStopID * stopOptions + currentTripT;
            if (conn.arrivalTime < stopArTime[arrivalIdx]) {
                stopArTime[arrivalIdx] = conn.arrivalTime;
                stopArConn[arrivalIdx] = i;
            }
        }

        //Check if we can transfer to this connection at the departure stop
        int transferPenalty = 120;
        for (int i = 0; i < maxTransferCount; i++) {
            int arrivalAtDep = stopArTime[conn.departureStopID * stopOptions + i];

            // Can we reach the new platform for departure?
            if (arrivalAtDep + transferPenalty <= conn.departureTime) {
                int newTransferC = i + 1;

                // Update trip state: if boarding now is better than how we boarded before
                if (newTransferC < tripsBoarded[conn.tripID]) {
                    tripsBoarded[conn.tripID] = newTransferC;
                }

                // Update arrival stop at the new transfer level
                if (conn.arrivalTime < stopArTime[conn.arrivalStopID * stopOptions + newTransferC]) {
                    stopArTime[conn.arrivalStopID * stopOptions + newTransferC] = conn.arrivalTime;
                    stopArConn[conn.arrivalStopID * stopOptions + newTransferC] = i;
                }
            }
        }
    }

    //Select the best arrival
    int bestTime = INF;
    int bestTransferK = -1;
    for (int k = 0; k <= maxTransferCount; k++) {
        int currStopInd = arrStopID * stopOptions + k;
        if (stopArTime[currStopInd] < bestTime) {
            bestTime = stopArTime[currStopInd];
            bestTransferK = k;
        }
    }

    std::vector<connection> resultJourney;
    
    //No way to get to end - empry return
    if (bestTime == INF) return resultJourney;

    //Backtracking the final solution
    int currentStop = arrStopID;
    int currentK = bestTransferK;

    while (currentStop != depStopID) {
        int currentIdx = (currentStop * stopOptions) + currentK;
        int connIdx = stopArConn[currentIdx];

        if (connIdx == -1) break;

        const auto& c = connectionsVector[connIdx];
        resultJourney.push_back(c);

        int prevStop = c.departureStopID;

        //Check if we need to look at a previous segment
        if (resultJourney.size() > 1) {
            const auto& nextSegmentInPath = resultJourney[resultJourney.size() - 2];

            //If the tripID is the SAME, we stayed on the vehicle. 
            //We do NOT decrement currentK.
            if (c.tripID == nextSegmentInPath.tripID) {
                //Stay-on logic: current tranfsfer count remains the same
            }
            else {
                //TripID changed: This was a transfer.
                if (currentK > 0) currentK--;
            }
        }

        currentStop = prevStop;
    }

    std::reverse(resultJourney.begin(), resultJourney.end());
    return resultJourney;


    
}
	