#include "DataHandler.h"
#include "ProjectPaths.h"

#include <cpr/cpr.h>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>

void DownloadData() {
	namespace fs = std::filesystem;

	const std::string DataPidLink = "https://data.pid.cz/PID_GTFS.zip";
	try {
		
		

		

	}
	catch (const fs::filesystem_error& e) {
		std::cerr << "Filesystem error creating data directory: " << e.what() << '\n';
	}
	catch (const std::exception& e) {
		std::cerr << "Error creating data directory: " << e.what() << '\n';
	}
}


void ProcessDownloadedData() {

}

