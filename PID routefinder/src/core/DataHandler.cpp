#include "DataHandler.h"
#include "ProjectPaths.h"

#include <cpr/cpr.h>
#include <fstream>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

bool FileManager::syncData() {
    
    cpr::Header header;
    std::string localDateString = "";

    if (fs::exists(versionFilePath)) {
        std::ifstream versionFile(versionFilePath);
        std::getline(versionFile, localDateString);

        if (!localDateString.empty()) {
            header["If-Modified-Since"] = localDateString;
        }
    }

    std::cout << "Checking for updates..." << std::endl;
    cpr::Response r = cpr::Get(cpr::Url{ PID_URL }, header);

    
    if (r.status_code == 304) {
        //Local file is still the latest
        
        std::cout << "Local file is still the latest" << std::endl;
        return false;
    }

    // Server has a new file
    if (r.status_code == 200) {
        std::cout << "Loading new data, this may take a few seconds" << std::endl;
        // Save the ZIP
        std::ofstream ofs(zipDataPath, std::ios::binary);
        ofs << r.text;

        // Save the NEW date string sent by the server for next time
        std::string serverDate = r.header["Last-Modified"];
        if (!serverDate.empty()) {
            std::ofstream vfs(versionFilePath);
            vfs << serverDate;
        }

        std::cout << "New version downloaded and version.txt updated." << std::endl;
        std::cout << zipDataPath << std::endl;
        return true;
    }

    std::cerr << "Download failed. HTTP: " << r.status_code << std::endl;
    return false;
}
    
void FileManager::extractData() {
    // Ensure the extraction directory exists
    fs::create_directories(extractedFolderPath);

    std::cout << "Extracting files..." << std::endl;

    // List of files you specifically want to pull out
    std::vector<std::string> needed = {
        "stops.txt", "stop_times.txt", "trips.txt",
        "calendar.txt", "calendar_dates.txt", "transfers.txt", "pathways.txt", "routes.txt"
    };

    for (const auto& name : needed) {
        // Construct a command: tar -xf <zip> -C <destination> <filename>
        // -x: extract
        // -f: file
        // -C: change directory (where to put the file)
        std::string command = "tar -xf \"" + zipDataPath.string() +
            "\" -C \"" + extractedFolderPath.string() +
            "\" " + name;

        // Redirect stderr to null to avoid "not found" spam if an optional file is missing
#ifdef _WIN32
        command += " 2>NUL";
#else
        command += " 2>/dev/null";
#endif

        // Execute the system command
        int result = std::system(command.c_str());

        if (result == 0) {
            std::cout << "  Extracted: " << name << std::endl;
        }
    }

    std::cout << "Success! Needed files extracted to: " << extractedFolderPath << std::endl;
}

