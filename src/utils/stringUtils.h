#ifndef STRINGUTILS_H
#define STRINGUTILS_H

#include <unordered_map>
#include <string>


class StringUtils {
public:
    //Translation table of all non UTF8 characters into UTF8 characters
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

    //Takes a string, returns a UTF8 lowercase string (using translation table)
    static std::string normalizeString(const std::string& input) {
        std::string result;
        result.reserve(input.length());

        for (size_t i = 0; i < input.length(); ++i) {
            char c = input[i];
            unsigned char uc = static_cast<unsigned char>(c);

            //Standard ASCII (0-127)
            if (uc < 128) {
                if (uc >= 'A' && uc <= 'Z') {
                    result += static_cast<char>(uc + 32); // Lowercase
                }
                else {
                    result += c;
                }
            }
            //Beyond ASCII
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

};

#endif 