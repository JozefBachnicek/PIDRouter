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

	int INF = 1e8; //Large enough so no time reaches there
	transferCount = userTransferCount;
	int stopOptions = transferCount + 1;


	stopArTime.resize(stopOptions * transferCount, INF);
	stopArConn.resize(stopOptions * transferCount, -1);
	tripsBoarded.resize(tripCount, INF);

	//We can reach start at current time in 0 transfers
	stopArTime[(stopOptions * depStopID) + 0] = depTime;

	

	
}