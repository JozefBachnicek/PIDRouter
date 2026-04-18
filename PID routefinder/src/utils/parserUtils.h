#ifndef PARSERUTILS_H
#define PARSERUTILS_H

#include <string>
#include <string_view>
#include <vector>

//Class containing all the functions for efficient parsing of files
class Parser {
public:
	
    //Parse the csv line into a vector of stringviews
    //The input (line) has to outlive the stringviews!!! 
    //Used to avoid (at least some) string copying.
    static std::vector<std::string_view> parseCsvLine(const std::string& line) {
        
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

                //Clean up whitespace/quotes from the view
                fields.push_back(trimView(field));

                fieldStart = i + 1;
                if (c == '\n' || c == '\r') break; // End of line
            }
        }
        return fields;
    }

private:
    //Primitive quotes remover (only handles first and last char quotes)
    static std::string_view trimQuotes(std::string_view field) {
        if (field.size() >= 2 && field.front() == '"' && field.back() == '"') {
            return field.substr(1, field.size() - 2);
        }
        return field;
    }

    //Removes lead/trail whitespaces and quotes
    static std::string_view trimView(std::string_view field) {
        //Trim leading whitespaces
        while (!field.empty() && (field.front() == ' ' || field.front() == '\t' || field.front() == '\r' || field.front() == '\n')) {
            field.remove_prefix(1);
        }

        //Trim trailing whitespaces
        while (!field.empty() && (field.back() == ' ' || field.back() == '\t' || field.back() == '\r' || field.back() == '\n')) {
            field.remove_suffix(1);
        }

        //Remove quotes
        if (field.size() >= 2 && field.front() == '"' && field.back() == '"') {
            field.remove_prefix(1);
            field.remove_suffix(1);
        }

        return field;
    }
};

#endif //!PARSERUTILS_H
