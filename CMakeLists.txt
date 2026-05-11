cmake_minimum_required(VERSION 3.21)
project(pid_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Enable multi-processor compilation for faster builds in Visual Studio
if(MSVC)
    add_compile_options(/MP) 
endif()

# Force static linking for all libraries to include them directly in the executable
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_STATIC_LIBRARIES ON CACHE BOOL "" FORCE)

# SFML (Version 2.6.1)
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.1
    GIT_SHALLOW TRUE # Downloads only the latest revision to save time
)

# Disable unnecessary SFML modules to speed up the build process
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE) # Using CPR for networking instead
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SFML)

# 2. Dear ImGui (v1.90.9 - ensures compatibility with imgui-sfml v2.6)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.9
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# 3. ImGui-SFML
# Set explicit paths so imgui-sfml can find the dependencies downloaded by FetchContent
set(IMGUI_DIR ${imgui_SOURCE_DIR} CACHE PATH "Path to ImGui" FORCE)
set(SFML_DIR ${sfml_BINARY_DIR} CACHE PATH "Path to SFML" FORCE)
set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "" FORCE)
set(IMGUI_SFML_IMGUI_DIR ${imgui_SOURCE_DIR} CACHE PATH "" FORCE)

FetchContent_Declare(
    imgui-sfml
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG v2.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui-sfml)

# 4. CPR (C++ Requests library for downloading GTFS data)
FetchContent_Declare(
    cpr
    GIT_REPOSITORY https://github.com/libcpr/cpr.git
    GIT_TAG 1.11.0
    GIT_SHALLOW TRUE
)
# Disable SSL tests and general testing to reduce build time
set(CPR_ENABLE_SSL ON CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(CPR_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CPR_BUILD_TESTS_SSL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cpr)

add_executable(pid_app "src/core/main.cpp" "src/core/DataHandler.h" "src/core/DataHandler.cpp" "src/core/ProjectPaths.cpp" "src/core/ProjectPaths.h" "src/core/preprocessor.h" "src/core/preprocessor.cpp" "src/utils/timeutils.h" "src/core/router.h" "src/utils/parserUtils.h" "src/core/router.cpp"   "src/UI/appUI.h" "src/UI/appUI.cpp" "src/utils/stringUtils.h")

# add this for pid_app (place after add_executable)
target_include_directories(pid_app PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(pid_app PRIVATE 
    ImGui-SFML::ImGui-SFML
    sfml-graphics
    cpr::cpr
)

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/assets
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
)

add_custom_command(TARGET pid_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/data" 
    "$<TARGET_FILE_DIR:pid_app>/data"
)

add_custom_command(TARGET pid_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:pid_app>/assets"
)