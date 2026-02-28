#ifndef DATAHANDLER_H
#define DATAHANDLER_H

#include <string>
#include <filesystem>

class GTFSDownloader {
public:
    const std::string PID_URL = "https://data.pid.cz/PID_GTFS.zip";

    bool syncData(const std::filesystem::path& zipPath, const std::filesystem::path& versionPath);
    
    void extractData(const std::filesystem::path& zipPath, const std::filesystem::path& destinationPath);

};

#endif // DATAHANDLER_H
