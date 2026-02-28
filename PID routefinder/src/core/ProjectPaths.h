#ifndef PROJECTPATHS_H
#define PROJECTPATHS_H

#include <filesystem>

namespace Project {
    //Return a path to the root of the project
    const std::filesystem::path& GetRoot();

    //Returns a path to a data subdirectory
    std::filesystem::path GetDataPath();
}

#endif 

