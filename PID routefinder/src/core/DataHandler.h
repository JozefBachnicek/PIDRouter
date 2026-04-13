#ifndef DATAHANDLER_H
#define DATAHANDLER_H

#include <string>
#include <filesystem>

//Class that handles all file name constants
class FileManager {
public:
    const std::string PID_URL = "https://data.pid.cz/PID_GTFS.zip";
    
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
    
    std::string routesFileName = "routes.txt";
    std::string calendarFileName = "calendar.txt";
    std::string calendarDatesFileName = "calendar_dates.txt";
    std::string tripFileName = "trips.txt";

    std::string stopTimesFileName = "stop_times.txt";

};

#endif // DATAHANDLER_H
