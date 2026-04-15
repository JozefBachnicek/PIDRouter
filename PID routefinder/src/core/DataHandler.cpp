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

void FileManager::saveBinary(const std::vector<connection>& connections) {
    std::filesystem::path binPath = connectionsBinary;
    // Use std::ios::trunc to ensure we overwrite any old data
    std::ofstream out(binPath, std::ios::binary | std::ios::trunc);

    if (!out) {
        std::cerr << "Failed to open " << binPath << " for writing" << std::endl;
        return;
    }

    size_t cSize = connections.size();
    out.write(reinterpret_cast<const char*>(&cSize), sizeof(cSize));
    if (cSize > 0) {
        out.write(reinterpret_cast<const char*>(connections.data()), cSize * sizeof(connection));
    }
}

void FileManager::loadBinary(std::vector<connection>& connections) {

    std::filesystem::path binPath = connectionsBinary;
    std::ifstream in(binPath, std::ios::binary);

    if (!in.is_open()) {
        std::cerr << "Binary cache not found: " << binPath << std::endl;
        return;
    }

    size_t cSize = 0;
    if (!in.read(reinterpret_cast<char*>(&cSize), sizeof(cSize))) return;

    //Sanity check to prevent bad alloc if file is corrupted
    if (cSize > 10000000) { //Prague has roughly 1,6m 
        std::cerr << "Binary file header looks corrupted!" << std::endl;
        return;
    }

    connections.resize(cSize);
    if (cSize > 0) {
        in.read(reinterpret_cast<char*>(connections.data()), cSize * sizeof(connection));
    }
}
