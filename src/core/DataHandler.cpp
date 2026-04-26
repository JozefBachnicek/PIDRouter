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
    //Ensure directory exists 
    std::filesystem::create_directories(extractedFolderPath);
    std::cout << "Extracting files..." << std::endl;

    std::string command;
#ifdef _WIN32
    command = "tar -xf \"" + zipDataPath.string() + "\" -C \"" + extractedFolderPath.string() + "\"";
    for (const auto& name : needed) {
        command += " " + name;
    }
    command += " 2>NUL";
#else
    // Linux: Using unzip to extract the WHOLE archive
    // -o = overwrite existing files
    // -d = destination directory
    command = "unzip -o \"" + zipDataPath.string() + "\" -d \"" + extractedFolderPath.string() + "\"";
#endif

    // Execute command
    int result = std::system(command.c_str());

    if (result == 0) {
        std::cout << "Success! Files extracted to: " << extractedFolderPath << std::endl;
    }
    else {
        std::cerr << "Warning: Extraction process returned error code " << result << std::endl;
    }
}
