#include "DataHandler.h"
#include "ProjectPaths.h"
#include <iostream>

#include <cpr/cpr.h>
#include <filesystem>

#include "preprocessor.h"
#include "router.h"
#include "utils/timeutils.h"
#include "UI/appUI.h"

//* Older test for testing the CSA at console. Given the UI, its mostly obsolete.
void smallCSAtest(Router& router, StopManager& sm, ConnectionManager& cm,
    std::string depStopGTFS, std::string arrStopGTFS, std::string time) {


    int depStop = sm.getInternalID(depStopGTFS);
    int arrStop = sm.getInternalID(arrStopGTFS);
    int gtfsTime = GTFSTimeToSecFast(time);

    if (depStop == -1 || arrStop == -1) {
        std::cerr << "CRITICAL ERROR: One or both stops were not found in the StopManager!" << std::endl;
        std::cerr << "Check if the GTFS IDs are correct." << std::endl;
        return;
    }

    // 2. SAFETY CHECK: Did the data load properly?
    if (cm.connectionsVector.empty() || cm.tripInternalToName.empty()) {
        std::cerr << "CRITICAL ERROR: Connections or Trips data is empty!" << std::endl;
        return;
    }

    std::cout << sm.stopsVector[depStop].commonName << sm.stopsVector[arrStop].commonName << std::endl;
    
    JourneyQuerry querry;
    querry.departureStopID = depStop;
    querry.arrivalStopID = arrStop;
    querry.depTimeHour = 8;
    querry.depTimeMin = 0;
    querry.maxTransfers = 5;
    std::vector<JourneyLeg> result = router.routerQuerry(querry);

    for (auto it = result.begin(); it != result.end(); it++) {
        JourneyLeg leg = *it;
        
        std::cout << leg.depStopName << " " << leg.arrStopName <<std::endl;
    }

}

void setupConsoleEncoding() {
#ifdef _WIN32
    std::system("chcp 65001"); //So win console handles utf8 well
#endif
}


int main() {
    //So win- console handles UTF-8 for debug stuff
    setupConsoleEncoding();

    // -------- Preprocessing -----------

    //Create all the needed paths for the project
    
    auto dataPath = Project::GetDataPath();
    FileManager fm(dataPath);

    std::filesystem::path zipFile = fm.zipDataPath;
    std::filesystem::path versionFile = fm.versionFilePath;
    std::filesystem::path extractedFolderPath = fm.extractedFolderPath;
    
    fm.setupExtractedFolder();
    
    //Sync data if new data is available
    bool wasChanged = fm.syncData();

    //If data wasnt changed, nothing happens
    //If data changed, extract them
    if (wasChanged) {
        //Extract from zip and preprare data
        try {
            fm.extractData();
        }
        catch (const std::exception& e) {
            std::cerr << "Error during zip extraction: " << e.what() << std::endl;
            return 1;
        }
    }
    
    //Generate the stopmanager - that is done always
    StopManager stopManager;

    //loadStopState is an int that is 0 for success, 1 for fail for now (int for future considerations)
    int loadStopsState = stopManager.loadStops(fm.stopFile);

    if (loadStopsState == 1) {
        //Loading stops failed for whatever reason, throw error
        std::cerr << "Error during stop loading" << std::endl;
        return 1;        
    }
    std::cout << "Stops successfully loaded" << std::endl;

    ConnectionManager cm;

    //Load Routes
    if (cm.loadRoutes(fm.routesFile)) {
        std::cerr << "Error during routes loading" << std::endl;
        return 1;
    }
    std::cout << "Roads successfully loaded" << std::endl;

    //Load calendar
    if (cm.loadCalendar(fm.calendarFile)) {
        std::cerr << "Error during calendar loading" << std::endl;
        return 1;
    }
    std::cout << "Calendar successfully loaded" << std::endl;

    //Load calendar dates (containing all the exceptions)
    if (cm.loadCalendarDates(fm.calendarDatesFile)) {
        std::cerr << "Error during calendar dates (exceptions) loading" << std::endl;
        return 1;
    }
    std::cout << "Calendar dates/exceptions successfully loaded" << std::endl;

    //Load trips
    if (cm.loadTrips(fm.tripsFile)) {
        std::cerr << "Error during trips loading" << std::endl;
        return 1;
    }
    std::cout << "Trips successfully loaded" << std::endl;

    std::filesystem::path connectionsBinPath = dataPath / "connections.bin";
    std::filesystem::path tripMapBinPath = dataPath / "tripsMapping.bin";
    
    if (!wasChanged && std::filesystem::exists(connectionsBinPath) && std::filesystem::exists(tripMapBinPath)){
        //We have current data that can be loaded from binary
        cm.loadBinary(connectionsBinPath);
        cm.loadTripsMapping(tripMapBinPath);
    }
    else {
        //Data changed, long load from file
        std::ifstream connectionsStream;
        std::filesystem::path stopTimesFile = extractedFolderPath / "stop_times.txt";
        
        //Try loading connections to connection manager from the file
        try {
            connectionsStream.open(stopTimesFile);
            if (!connectionsStream.is_open()) {
                throw std::runtime_error("Could not open stop_times.txt at path: " + stopTimesFile.string());
            }
            std::cout << "Loading connections, this may take a while" << std::endl;
            //Handle the logic to the connections stream
            cm.loadConnections(connectionsStream, stopManager);
            connectionsStream.close();
        }
        catch (const std::exception& e) {
            //No binary, no valid connection files, throw error
            std::cerr << "Error during connection loading: " << e.what() << std::endl;
            return 1;
        }

        //Save binary
        try {
            cm.saveBinary(connectionsBinPath);
            cm.saveTripsMapping(tripMapBinPath);
        }
        catch (const std::exception & e) {
            std::cerr << "Binary connections file failed to save" << e.what() << std::endl;
            //Not fatal (every load will be a long one), continue without it
            
            //Debug
            std::cout << "Binary connections save failed" << std::endl;
        }

    }
    std::cout << "Connections successfully loaded" << std::endl;


    int stopCount = stopManager.stopsVector.size();
    int tripCount = cm.tripInternalToName.size();

    //The public transport router itself
    Router router(cm.connectionsVector, stopCount, tripCount, stopManager, cm);
    
    
    //Testing CSA at console - whether we get valid connection array
    //Currently not needed
    /*
    //Strasnicka - Veleslavin
    smallCSAtest(router, stopManager, connectionManager,
        "U713Z102P", "U462Z102P", "07:30:00");

    //Nadr. Holesovice - Veleslavin
    smallCSAtest(router, stopManager, connectionManager,
        "U115Z8P", "U462Z102P", "07:30:00");

    //Pelc - Sprava socialniho zabez
    smallCSAtest(router, stopManager, connectionManager,
        "U536Z3P", "U817Z1P", "19:30:00");
    //Ssz - Pelc
    smallCSAtest(router, stopManager, connectionManager,
        "U817Z1P", "U536Z3P", "19:30:00");

    //Praha hl.n - Kolín
    smallCSAtest(router, stopManager, connectionManager,
        "U142Z301", "U2816Z301", "7:30:00");
        */

    
    
    //UI stuff

    AppUI ui(router, stopManager);

    std::cout << "Starting UI..." << std::endl;
    ui.run();

    return 0;
}

