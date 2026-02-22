#include "ProjectPaths.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#elif __linux__
#include <unistd.h>
#include <limits.h>
#endif

namespace fs = std::filesystem;

namespace Project {

    // Internal helper to find where the binary is sitting right now
    static fs::path GetExecutableLocation() {
#ifdef _WIN32
        wchar_t path[MAX_PATH] = { 0 };
        GetModuleFileNameW(NULL, path, MAX_PATH);
        return fs::path(path).parent_path();
#elif __linux__
        char result[PATH_MAX];
        ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
        return fs::path(std::string(result, (count > 0) ? count : 0)).parent_path();
#endif
    }

    const fs::path& GetRoot() {
        static fs::path root = []() {
            fs::path check = GetExecutableLocation();
            std::cout << "Debug: Executable is at: " << check << std::endl; // ADD THIS

            // Walk up until we find a marker file
            while (check.has_parent_path()) {
                // Check for a marker you know exists at the root
                if (fs::exists(check / "CMakeLists.txt")) {
                    return fs::canonical(check);
                }
                check = check.parent_path();
            }
            return fs::current_path(); // Last resort
            }();
        return root;
    }

    //Returns path to the data folder
    std::filesystem::path GetDataPath() {
        fs::path dataDir = GetRoot() / "data";
        if (!fs::exists(dataDir)) {
            fs::create_directories(dataDir);
        }
        return dataDir;
    }

    

} // namespace Project