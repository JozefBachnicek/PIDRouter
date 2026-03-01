#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <sstream>
#include <unordered_map>

class Parser {
public:
	
	std::vector<std::string> parseCSVline(const std::string & dataLine) {
		//Read a csv line, returns a list of values
		std::vector<std::string> cells;
		std::string cell;
		std::stringstream ss(dataLine);

		while (std::getline(ss, cell, ',')) {
			cells.push_back(cell);
		}
		return cells;

	}

	
};


class stringUtils {
    static std::string normalizeStream(std::istream& is) {
        std::string result;
        char c;
        bool inQuotes = false;

        // Translation map for search-ready ASCII
        static const std::unordered_map<std::string, std::string> translationTable = {
            {"Á","a"}, {"á","a"}, {"Č","c"}, {"č","c"}, {"Ď","d"}, {"ď","d"},
            {"É","e"}, {"é","e"}, {"Ě","e"}, {"ě","e"}, {"Í","i"}, {"í","i"},
            {"Ň","n"}, {"ň","n"}, {"Ó","o"}, {"ó","o"}, {"Ř","r"}, {"ř","r"},
            {"Š","s"}, {"š","s"}, {"Ť","t"}, {"ť","t"}, {"Ú","u"}, {"ú","u"},
            {"Ů","u"}, {"ů","u"}, {"Ý","y"}, {"ý","y"}, {"Ž","z"}, {"ž","z"},
            {"Ĺ","l"}, {"ĺ","l"}, {"Ľ","l"}, {"ľ","l"}, {"Ŕ","r"}, {"ŕ","r"},
            {"Ä","a"}, {"ä","a"}, {"Ö","o"}, {"ö","o"}, {"Ü","u"}, {"ü","u"}, {"ß","ss"}
        };

        while (is.get(c)) {
            unsigned char uc = static_cast<unsigned char>(c);

            //All the weird acting characters
            if (c == '"') { inQuotes = !inQuotes; continue; }
            if (c == ',' && !inQuotes) break;
            if (c == '\n' || c == '\r') break;

            //Everything that is in ascii to 127
            if (uc < 128) {
                if (uc >= 'A' && uc <= 'Z') {
                    result += static_cast<char>(uc + 32); // Lowercase
                }
                else {
                    result += c; //Keeps everything non-upper as is
                }
            }

            // 3. Multi-byte Czech/German/Slovak (ASCII 128+)
            else if (uc >= 0xC0) {
                std::string multiByte;
                multiByte += c;
                // Peak and grab the rest of the UTF-8 sequence (usually 1 more byte for Czech/German)
                if (uc >= 0xC0 && uc <= 0xDF) {
                    multiByte += (char)is.get();
                }
                else if (uc >= 0xE0 && uc <= 0xEF) {
                    multiByte += (char)is.get();
                    multiByte += (char)is.get();
                }

                if (translationTable.count(multiByte)) {
                    result += translationTable.at(multiByte);
                }
                else {
                    // If not in table, we keep it or discard it
                    // For searchName, we usually want to keep it or lowercase it
                    result += multiByte;
                }
            }
            else {
                result += c;
            }
        }
        return result;
    
	}


};

#endif //!PARSER_H
