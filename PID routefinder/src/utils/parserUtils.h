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
    {"\xC3\x81","a"}, {"\xC3\xA1","a"}, {"\xC4\x8C","c"}, {"\xC4\x8D","c"},
    {"\xC4\x8E","d"}, {"\xC4\x8F","d"}, {"\xC3\x89","e"}, {"\xC3\xA9","e"},
    {"\xC4\x9A","e"}, {"\xC4\x9B","e"}, {"\xC3\x8D","i"}, {"\xC3\xAD","i"},
    {"\xC5\x87","n"}, {"\xC5\x88","n"}, {"\xC3\x93","o"}, {"\xC3\xB3","o"},
    {"\xC5\x98","r"}, {"\xC5\x99","r"}, {"\xC5\xA0","s"}, {"\xC5\xA1","s"},
    {"\xC5\xA4","t"}, {"\xC5\xA5","t"}, {"\xC3\x9A","u"}, {"\xC3\xBA","u"},
    {"\xC5\xAE","u"}, {"\xC5\xAF","u"}, {"\xC3\x9D","y"}, {"\xC3\xBD","y"},
    {"\xC5\xBD","z"}, {"\xC5\xBE","z"}, {"\xC4\xB9","l"}, {"\xC4\xBA","l"},
    {"\xC4\xBD","l"}, {"\xC4\xBE","l"}, {"\xC5\x94","r"}, {"\xC5\x95","r"},
    {"\xC3\x84","a"}, {"\xC3\xA4","a"}, {"\xC3\x96","o"}, {"\xC3\xB6","o"},
    {"\xC3\x9C","u"}, {"\xC3\xBC","u"}, {"\xC3\x9F","ss"}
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
            else if (uc >= 0xC0) {
                std::string multiByte;
                multiByte += input[i];

                int extraBytes = 0;
                if (uc >= 0xC0 && uc <= 0xDF) extraBytes = 1;
                else if (uc >= 0xE0 && uc <= 0xEF) extraBytes = 2;

                // Check if we have enough bytes left in the string to actually grab them
                if (i + extraBytes < input.length()) {
                    for (int j = 0; j < extraBytes; ++j) {
                        multiByte += input[++i];
                    }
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
