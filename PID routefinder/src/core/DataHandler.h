#ifndef DATAHANDLER_H
#define DATAHANDLER_H

#include <string>
#include <filesystem>

#include "preprocessor.h"

//Class that handles all file name constants
class FileManager {
public:
    static constexpr std::string_view PID_URL = "https://data.pid.cz/PID_GTFS.zip";
    
    FileManager(std::filesystem::path dataPath_) : dataPath(dataPath_) {};
    
    std::filesystem::path dataPath;

    std::filesystem::path zipDataPath = dataPath / "gtfs_data.zip";
    std::filesystem::path versionFilePath = dataPath / "version.txt";
    std::filesystem::path extractedFolderPath = dataPath / "extracted";

    void setupExtractedFolder() {
        //Create folder to extract data to (if needed)
        if (!std::filesystem::exists(extractedFolderPath)) {
            std::filesystem::create_directories(extractedFolderPath);
        }
    }

    //Checks if new data is available, if it is, download them and return true, else false
    bool syncData();

    void extractData();

    std::filesystem::path stopFile = extractedFolderPath / "stops.txt";
    
    std::filesystem::path routesFile = extractedFolderPath /"routes.txt";
    std::filesystem::path calendarFile = extractedFolderPath / "calendar.txt";
    std::filesystem::path calendarDatesFile = extractedFolderPath / "calendar_dates.txt";
    std::filesystem::path tripsFile = extractedFolderPath / "trips.txt";

    std::filesystem::path stopTimesFile = extractedFolderPath / "stop_times.txt";
    std::filesystem::path connectionsBinary = dataPath / "connections.bin";

    void saveBinary(const std::vector<connection>& connections);
    void loadBinary(std::vector<connection>& connections);

private:

};

#endif // DATAHANDLER_H
