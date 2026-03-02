#include "preprocessor.h"
#include <string>

#include "utils/parserUtils.h"


void StopManager::loadStops(std::ifstream& stopFile) {
	std::string line;
	Parser parser;
	StringUtils stringUtils;
	
	//Empty read first line, if empty, safely returnf
	if (!std::getline(stopFile, line)) {
		return;
	}
	while(getline(stopFile, line)) {
		if (line.empty()) continue;
		std::vector<std::string> data = parser.parseCSVline(line);
		if (data.empty()) continue;

		//File structure
		//stop_id,stop_name,stop_lat,stop_lon,zone_id,stop_url,location_type,parent_station,wheelchair_boarding,level_id,platform_code,asw_node_id,asw_stop_id,zone_region_type
		std::string gtfsId = data[0];
		stringUtils.trim(gtfsId);
		if (gtfsId.empty()) continue;

		//If stop with given

	}

	
}