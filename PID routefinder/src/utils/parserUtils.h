#ifndef PARSERUTILS_H
#define PARSERUTILS_H

#include <string>
#include <string_view>
#include <vector>
#include <sstream>
#include <unordered_map>
#include <istream>

class Parser {
public:
	
    //Parse the csv line into a vector of stringviews
    std::vector<std::string_view> parseCsvLine(const std::string& line) {
        std::vector<std::string_view> fields;
        bool inQuotes = false;
        size_t fieldStart = 0;

        for (size_t i = 0; i <= line.length(); ++i) {
            char c = (i < line.length()) ? line[i] : '\n';

            if (c == '"') {
                inQuotes = !inQuotes; //Toggle quote state
            }
            else if ((c == ',' || c == '\n' || c == '\r') && !inQuotes) {
                //We found a real delimiter
                size_t len = i - fieldStart;
                std::string_view field(line.data() + fieldStart, len);

                // Optional: Clean up quotes from the view
                fields.push_back(trimQuotes(field));

                fieldStart = i + 1;
                if (c == '\n' || c == '\r') break; // End of line
            }
        }
        return fields;
    }

    int parseAswNode(std::string stopId) {
        // Logic to strip 'U' and 'Z...' to get the middle number
        // Example: "U279Z1" -> 279
        return std::stoi(stopId.substr(1, stopId.find_first_of("ZV") - 1));
    }

    int parseAswPlatform(std::string stopId) {
        // Example cases: "U279Z101P", "U279Z101", "U279"
        size_t zPos = stopId.find_first_of("ZVKS");

        if (zPos != std::string::npos && zPos + 1 < stopId.length()) {
            std::string platformPart = stopId.substr(zPos + 1);

            // Remove trailing 'P' or other non-digit characters
            // We look for the first character that isn't a number
            size_t lastDigit = platformPart.find_first_not_of("0123456789");

            if (lastDigit != std::string::npos) {
                platformPart = platformPart.substr(0, lastDigit);
            }

            // Final check: is the string empty after stripping?
            if (!platformPart.empty()) {
                return std::stoi(platformPart);
            }
        }
        return 0; // Default if no platform info exists
    }


private:
    std::string_view trimQuotes(std::string_view field) {
        if (field.size() >= 2 && field.front() == '"' && field.back() == '"') {
            return field.substr(1, field.size() - 2);
        }
        return field;
    }
};

class StringUtils {
public:
    inline static const std::unordered_map<std::string, std::string> translationTable = {
        {"Á","a"}, {"á","a"}, {"Č","c"}, {"č","c"}, {"Ď","d"}, {"ď","d"},
        {"É","e"}, {"é","e"}, {"Ě","e"}, {"ě","e"}, {"Í","i"}, {"í","i"},
        {"Ň","n"}, {"ň","n"}, {"Ó","o"}, {"ó","o"}, {"Ř","r"}, {"ř","r"},
        {"Š","s"}, {"š","s"}, {"Ť","t"}, {"ť","t"}, {"Ú","u"}, {"ú","u"},
        {"Ů","u"}, {"ů","u"}, {"Ý","y"}, {"ý","y"}, {"Ž","z"}, {"ž","z"},
        {"Ĺ","l"}, {"ĺ","l"}, {"Ľ","l"}, {"ľ","l"}, {"Ŕ","r"}, {"ŕ","r"},
        {"Ä","a"}, {"ä","a"}, {"Ö","o"}, {"ö","o"}, {"Ü","u"}, {"ü","u"}, {"ß","ss"}
    };

    static std::string normalizeStream(std::istream& is) {
        std::string result;
        char c;
        bool inQuotes = false;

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

    static std::string normalizeString(const std::string& input) {
        std::string result;
        bool inQuotes = false;

        for (size_t i = 0; i < input.length(); ++i) {
            char c = input[i];
            unsigned char uc = static_cast<unsigned char>(c);

            // 1. Structural/CSV logic
            if (c == '"') { inQuotes = !inQuotes; continue; }
            if (c == ',' && !inQuotes) break;
            if (c == '\n' || c == '\r') break;

            // 2. Standard ASCII (0-127)
            if (uc < 128) {
                if (uc >= 'A' && uc <= 'Z') {
                    result += static_cast<char>(uc + 32); // Lowercase
                }
                else {
                    result += c;
                }
            }
            // 3. Multi-byte (UTF-8) logic
            else if (uc >= 0xC0) {
                std::string multiByte;
                multiByte += c;

                // Determine how many extra bytes to grab based on the lead byte
                int extraBytes = 0;
                if (uc >= 0xC0 && uc <= 0xDF) extraBytes = 1;      // 2-byte sequence
                else if (uc >= 0xE0 && uc <= 0xEF) extraBytes = 2; // 3-byte sequence
                else if (uc >= 0xF0 && uc <= 0xF7) extraBytes = 3; // 4-byte sequence

                // Grab the bytes from the string, ensuring we don't go out of bounds
                for (int j = 0; j < extraBytes && (i + 1) < input.length(); ++j) {
                    multiByte += input[++i];
                }

                if (translationTable.count(multiByte)) {
                    result += translationTable.at(multiByte);
                }
                else {
                    result += multiByte;
                }
            }
            else {
                result += c;
            }
        }
        return result;
    }

    static void trim(std::string& s) {
        const char* ws = " \t\n\r\"";

        size_t first = s.find_first_not_of(ws);
        if (first == std::string::npos) {
            s.clear();
            return;
        }

        size_t last = s.find_last_not_of(ws);
        s = s.substr(first, (last - first + 1));
    }
};

#endif //!PARSERUTILS_H
