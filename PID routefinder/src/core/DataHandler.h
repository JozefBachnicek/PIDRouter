#ifndef DATAHANDLER_H
#define DATAHANDLER_H

#include <string>
#include <filesystem>

#include "preprocessor.h"

//Class that handles HTTP comunication, zip extraction and manages filepaths
//Also handles reading/writing binary of connections vector.
//Doesnt handle parsing of GTFS files (see preprocessor cpp/h)
class FileManager {
public:
    //Link, where PID shares its public transport schedule in GTFS format
    static constexpr std::string_view PID_URL = "https://data.pid.cz/PID_GTFS.zip";
    
    //List of all gtfs files needed by the routes
    const std::vector<std::string> needed = {
        "stops.txt", "stop_times.txt", "trips.txt",
        "calendar.txt", "calendar_dates.txt", "transfers.txt", "routes.txt"
    };

    FileManager(std::filesystem::path dataPath_) : dataPath(dataPath_) {};
    
    void setupExtractedFolder() {
        //Create folder to extract data to (if needed)
        if (!std::filesystem::exists(extractedFolderPath)) {
            std::filesystem::create_directories(extractedFolderPath);
        }
    }

    //Downloads data and returns true if new data from pid can and was downloaded
    //Returns false otherwise
    bool syncData();

    //Handles data extraction from data folder to extracted folder
    void extractData();

    //Saves connection vector into a binary file
    void saveBinary(const std::vector<connection>& connections);
    //Loads binary from a .bin file into the given vector
    void loadBinary(std::vector<connection>& connections);

    //Public getters for filesystem::paths 
    const std::filesystem::path& getDataPath() const { return dataPath; }
    const std::filesystem::path& getZipDataPath() const { return zipDataPath; }
    const std::filesystem::path& getVersionFilePath() const { return versionFilePath; }
    const std::filesystem::path& getExtractedFolderPath() const { return extractedFolderPath; }
    const std::filesystem::path& getStopFile() const { return stopFile; }
    const std::filesystem::path& getRoutesFile() const { return routesFile; }
    const std::filesystem::path& getCalendarFile() const { return calendarFile; }
    const std::filesystem::path& getCalendarDatesFile() const { return calendarDatesFile; }
    const std::filesystem::path& getTripsFile() const { return tripsFile; }
    const std::filesystem::path& getStopTimesFile() const { return stopTimesFile; }
    const std::filesystem::path& getConnectionsBinary() const { return connectionsBinary; }


private:
    std::filesystem::path dataPath;

    std::filesystem::path zipDataPath = dataPath / "gtfs_data.zip";
    std::filesystem::path versionFilePath = dataPath / "version.txt";
    std::filesystem::path extractedFolderPath = dataPath / "extracted";
    std::filesystem::path stopFile = extractedFolderPath / "stops.txt";

    std::filesystem::path routesFile = extractedFolderPath / "routes.txt";
    std::filesystem::path calendarFile = extractedFolderPath / "calendar.txt";
    std::filesystem::path calendarDatesFile = extractedFolderPath / "calendar_dates.txt";
    std::filesystem::path tripsFile = extractedFolderPath / "trips.txt";

    std::filesystem::path stopTimesFile = extractedFolderPath / "stop_times.txt";
    std::filesystem::path connectionsBinary = dataPath / "connections.bin";

};

#endif // DATAHANDLER_H
