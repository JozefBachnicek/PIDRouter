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

    //If version file exists, then prepare the header
    if (fs::exists(versionFilePath)) {
        std::ifstream versionFile(versionFilePath);
        std::getline(versionFile, localDateString);

        if (!localDateString.empty()) {
            header["If-Modified-Since"] = localDateString;
        }
    }

    std::cout << "Checking for updates..." << std::endl;

    //Check status
    cpr::Response check = cpr::Head(cpr::Url{ PID_URL }, header);

    //304 - nothing changed, the data is valid
    if (check.status_code == 304) {
        std::cout << "Local file is still the latest" << std::endl;
        return false;
    }

    //200 - Server has a new file, download it
    if (check.status_code == 200) {
        std::cout << "Loading new data, this may take a few seconds..." << std::endl;

        std::ofstream ofs(zipDataPath, std::ios::binary);

        cpr::Response r = cpr::Download(ofs, cpr::Url{ PID_URL }, header);

        //If the download was successful, update the version file
        if (r.status_code == 200) {
            std::string serverDate = r.header["Last-Modified"];
            if (!serverDate.empty()) {
                std::ofstream vfs(versionFilePath, std::ios::trunc);
                vfs << serverDate;
            }

            std::cout << "New version downloaded and version.txt updated." << std::endl;
            std::cout << zipDataPath << std::endl;
            return true;
        }
        else {
            std::cerr << "Streaming download failed. HTTP: " << r.status_code << std::endl;
            return false;
        }
    }

    std::cerr << "Update check failed. HTTP: " << check.status_code << std::endl;
    return false;
}
void FileManager::extractData() {
    //If directory for extracted files doesnt exist, create it
    fs::create_directories(extractedFolderPath);
    std::cout << "Extracting files..." << std::endl;

    //Using OS calls to avoid using libraries (wasnt able to multiplatform the libraries)
    std::string command = "tar -xf \"" + zipDataPath.string() +
        "\" -C \"" + extractedFolderPath.string() + "\"";

    for (const auto& name : needed) {
        command += " " + name;
    }

    // Redirect stderr
#ifdef _WIN32
    command += " 2>NUL";
#else
    command += " 2>/dev/null";
#endif
    //Execute command
    int result = std::system(command.c_str());

    if (result == 0) {
        std::cout << "Success! Needed files extracted to: " << extractedFolderPath << std::endl;
    }
    else {
        std::cerr << "Warning: Some files may not have extracted correctly." << std::endl;
    }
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
    constexpr size_t MAX_SAFE_CONNECTIONS = 10000000; //Prague has ~1.6m, so 10m is surely too much
    constexpr size_t MIN_SAFE_CONNECTIONS = 100000; //Prague has ~1.6m, so 100000 is too little

    
    std::filesystem::path binPath = connectionsBinary;
    std::ifstream in(binPath, std::ios::binary);

    if (!in.is_open()) {
        std::cerr << "Binary cache not found: " << binPath << std::endl;
        return;
    }

    size_t cSize = 0;
    if (!in.read(reinterpret_cast<char*>(&cSize), sizeof(cSize))) return;

    //Sanity check to prevent bad alloc if file is corrupted
    if ((cSize > MAX_SAFE_CONNECTIONS) || (MIN_SAFE_CONNECTIONS > cSize)) { //Prague has roughly 1,6m 
        std::cerr << "Binary file header looks corrupted!" << std::endl;
        return;
    }

    connections.resize(cSize);
    if (cSize > 0) {
        in.read(reinterpret_cast<char*>(connections.data()), cSize * sizeof(connection));
    }
}
