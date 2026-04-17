#include "DataHandler.h"
#include "ProjectPaths.h"
#include <iostream>

#include <cpr/cpr.h>
#include <filesystem>

#include "preprocessor.h"
#include "router.h"
#include "utils/timeutils.h"
#include "UI/appUI.h"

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

    std::filesystem::path zipFile = fm.getZipDataPath();
    std::filesystem::path versionFile = fm.getVersionFilePath();
    std::filesystem::path extractedFolderPath = fm.getExtractedFolderPath();
    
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
    int loadStopsState = stopManager.loadStops(fm.getStopFile());

    if (loadStopsState == 1) {
        //Loading stops failed for whatever reason, throw error
        std::cerr << "Error during stop loading" << std::endl;
        return 1;        
    }
    std::cout << "Stops successfully loaded" << std::endl;

    ConnectionManager cm;

    //Load Routes
    if (cm.loadRoutes(fm.getRoutesFile())) {
        std::cerr << "Error during routes loading" << std::endl;
        return 1;
    }
    std::cout << "Roads successfully loaded" << std::endl;

    //Load calendar
    if (cm.loadCalendar(fm.getCalendarFile())) {
        std::cerr << "Error during calendar loading" << std::endl;
        return 1;
    }
    std::cout << "Calendar successfully loaded" << std::endl;

    //Load calendar dates (containing all the exceptions)
    if (cm.loadCalendarDates(fm.getCalendarDatesFile())) {
        std::cerr << "Error during calendar dates (exceptions) loading" << std::endl;
        return 1;
    }
    std::cout << "Calendar dates/exceptions successfully loaded" << std::endl;

    //Load trips
    if (cm.loadTrips(fm.getTripsFile())) {
        std::cerr << "Error during trips loading" << std::endl;
        return 1;
    }
    std::cout << "Trips successfully loaded" << std::endl;

    bool loadedFromBinary = false;
    //If we can load old data from binary file, load them
    if (!wasChanged && std::filesystem::exists(fm.getConnectionsBinary()) ){
        //We have current data that can be loaded from binary
        loadedFromBinary = cm.loadConnectionsBinary(fm.getConnectionsBinary());
        
    }
    if(!loadedFromBinary) {
        //Data changed, long load from file   
        if (cm.loadConnections(fm.getStopTimesFile(), stopManager)) {
            std::cerr << "Error during connections loading" << std::endl;
            return 1;
        }
        std::cout << "Connections successfully loaded" << std::endl;

        //Save binary
        try {
            cm.saveConnectionsBinary(fm.getConnectionsBinary());
        }
        catch (const std::exception & e) {
            std::cerr << "Binary connections file failed to save" << e.what() << std::endl;
            //Not fatal (every load will be a long one), continue without it

        }

    }
    std::cout << "Connections successfully loaded" << std::endl;


    //The public transport router itself
    Router router(stopManager, cm);
      
    //UI stuff

    AppUI ui(router, stopManager);

    std::cout << "Starting UI..." << std::endl;
    ui.run();

    return 0;
}

