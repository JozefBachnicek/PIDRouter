#include "DataHandler.h"
#include "ProjectPaths.h"
#include <iostream>

#include <cpr/cpr.h>
#include <filesystem>

#include "preprocessor.h"
#include "router.h"
#include "utils/timeutils.h"
#include "UI/appUI.h"

/*void testSetup() {
    //Old code from tech demo, not used in practice
    sf::RenderWindow window(sf::VideoMode(800, 600), "PID Routefinder");
    window.setFramerateLimit(60);
    ImGui::SFML::Init(window);

    std::string statusMessage = "Pripraveny.";

    sf::Clock deltaClock;
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) window.close();
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        ImGui::Begin("GTFS Downloader");
        ImGui::Text("Status: %s", statusMessage.c_str());

        if (ImGui::Button("Stiahnut testovacie data")) {
            statusMessage = "Stahujem...";
            // CPR test
            cpr::Response r = cpr::Get(cpr::Url{ "https://httpbin.org/get" });
            if (r.status_code == 200) statusMessage = "Data stiahnute uspesne!";
            else statusMessage = "Chyba pri stahovani.";
        }
        ImGui::End();

        window.clear();
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return;
}*/

int stopsLoading(StopManager &stopManager, std::filesystem::path extractedFolderPath, std::string & fileName) {
    //Args - ref to stopmanager we have for router, path to folder with data, name of stops.txt gtfs data
    //Loads stop objects to stopmanager using its method 

    std::ifstream stopStream;
    std::filesystem::path stopsFile = extractedFolderPath / fileName;
    try {
        stopStream.open(stopsFile);
        if (!stopStream.is_open()) {
            throw std::runtime_error("Could not open stops.txt at path: " + stopsFile.string());
        }
        //Handles all specific logic of loading stop to the manager
        stopManager.loadStops(stopStream);
        stopStream.close();
    }
    catch (const std::exception& e) {
        std::cerr << "Error during stop loading: " << e.what() << std::endl;
        return 1;
    }
    std::cout << "Stops successfully loaded." << std::endl;
    return 0;
}

//* Old test for testing the CSA at console. Given the UI, it can be replaced.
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

    //Preprocessing

    //Create all the needed paths for the project
    auto dataPath = Project::GetDataPath();
    std::filesystem::path zipFile = dataPath / "gtfs_data.zip";
    std::filesystem::path versionFile = dataPath / "version.txt";
    std::filesystem::path extractedFolderPath = dataPath / "extracted";
    
    //Create folder to extract data to (if needed)
    if (!std::filesystem::exists(extractedFolderPath)) {
        std::filesystem::create_directories(extractedFolderPath);
    }

    //Downloader handles download to downloader.
    //It downloads data and switches flag if needed
    GTFSDownloader downloader;
    bool wasChanged = downloader.syncData(zipFile, versionFile);

    //If data wasnt changed, nothing happens
    //If data changed, extract them
    if (wasChanged) {
        //Extract from zip and preprare data
        try {
            downloader.extractData(zipFile, extractedFolderPath);
        }
        catch (const std::exception& e) {
            //Rather throw error then run with old data
            std::cerr << "Error during zip extraction: " << e.what() << std::endl;
            return 1;
        }
    }
    
    //Generate the stopmanager - that is done always
    StopManager stopManager;
    std::string stopFileName = "stops.txt";

    //loadStopState is an int that is 0 for success, 1 for fail for now (int for future considerations)
    int loadStopsState = stopsLoading(stopManager, extractedFolderPath, stopFileName);

    if (loadStopsState == 1) {
        //Again, cant afford data mismatch
        std::cout << "Stops failed to load" << std::endl;
        return 1;
    }

    //Generate the connections manager 
    //If data didnt change and binary exists, load it from binary
    //If data changed, load it from the .txt file(s)

    ConnectionManager connectionManager;
    std::filesystem::path connectionsBinPath = dataPath / "connections.bin";
    std::filesystem::path tripMapBinPath = dataPath / "tripsMapping.bin";
    
    if (!wasChanged && std::filesystem::exists(connectionsBinPath) && std::filesystem::exists(tripMapBinPath)){
        //We have current data that can be loaded from binary
        connectionManager.loadBinary(connectionsBinPath);
        connectionManager.loadTripsMapping(tripMapBinPath);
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
            std::cout << "Loading connection, this may take a while" << std::endl;
            //Handle the logic to the connections stream
            connectionManager.loadConnections(connectionsStream, stopManager);
            connectionsStream.close();
        }
        catch (const std::exception& e) {
            //No binary, no valid connection files, throw error
            std::cerr << "Error during connection loading: " << e.what() << std::endl;
            return 1;
        }

        //Save binary
        try {
            connectionManager.saveBinary(connectionsBinPath);
            connectionManager.saveTripsMapping(tripMapBinPath);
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
    int tripCount = connectionManager.tripInternalToName.size();

    //The public transport router itself
    Router router(connectionManager.connectionsVector, stopCount, tripCount, stopManager, connectionManager);
    
    
    //Testing CSA at console - whether we get valid connection array
    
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
        

    
    
    //UI stuff

    AppUI ui(router, stopManager);

    std::cout << "Starting UI..." << std::endl;
    ui.run();

    return 0;
}

