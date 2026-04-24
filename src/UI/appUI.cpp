#include "appUI.h"
#include "imgui.h"
#include "imgui-SFML.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Event.hpp>
#include <utils/parserUtils.h>

#include <string>
#include <unordered_set>
#include <chrono>
#include <ctime>

//Initialize state in the constructor
AppUI::AppUI(Router& r, StopManager& s)
    : router(r), sm(s), departureStopID(-1), arrivalStopID(-1),
    maxTransfers(5), searchCompleted(false), routeFound(false), 
    departureHour(8), departureMinute(0), selectedDateIndex(0) {

    generateDateOptions();
}

void AppUI::run() {
    sf::RenderWindow window(sf::VideoMode(1200, 900), "PID Route Finder");
    window.setFramerateLimit(60);

    window.requestFocus();
    ImGui::SFML::Init(window);

    ImGui::GetIO().FontGlobalScale = 1.0f;
    sf::Clock deltaClock;

    ImGuiIO& io = ImGui::GetIO();

    //Set up fonts so it can handle czech symbols (if not working, ? replaces them)
    //Define ranges (static so they stay in memory until font is built)
    static const ImWchar ranges[] = {
        0x0020, 0x00FF, // Basic Latin + Latin Supplement (á, é, í, ó, ú, etc.)
        0x0100, 0x017F, // Latin Extended-A (č, ď, ě, ň, ř, š, ť, ů, ž, etc.)
        0,
    };

    io.Fonts->Clear();
    ImFont* mainFont = io.Fonts->AddFontFromFileTTF("assets/Roboto-Regular.ttf", 20.0f, NULL, ranges);

    if (mainFont == nullptr) {
        //Fallback if font cant be found
        printf("ERROR: Could not load assets/Roboto-Regular.ttf.\n");
    }
    ImGui::SFML::UpdateFontTexture();
    io.FontDefault = mainFont;

    //App logic itself
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) {
                window.close();
            }
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        //Draw the UI
        drawMainWindow();

        window.clear(sf::Color(40, 40, 40));
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
}

//Generates date options both for user and in format for router based on system clock
void AppUI::generateDateOptions() {
    dateLabels.clear();
    dateValues.clear();

    //Get current time
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm* localTime = std::localtime(&now_c);

    for (int i = 0; i < 10; ++i) {
        //Calculate the future date
        auto futureTime = now + std::chrono::hours(i * 24);
        std::time_t future_c = std::chrono::system_clock::to_time_t(futureTime);
        std::tm* future_tm = std::localtime(&future_c);

        //Generate the integer value (YYYYMMDD)
        int year = future_tm->tm_year + 1900;
        int month = future_tm->tm_mon + 1;
        int day = future_tm->tm_mday;
        int yyyymmdd = (year * 10000) + (month * 100) + day;
        dateValues.push_back(yyyymmdd);

        //Add better labels for today/tomorrow
        if (i == 0) {
            dateLabels.push_back("Today");
        }
        else if (i == 1) {
            dateLabels.push_back("Tomorrow");
        }
        else {
            char buffer[32];
            // Output is "DD.MM"
            snprintf(buffer, sizeof(buffer), "%02d.%02d", day, month);
            dateLabels.push_back(std::string(buffer));
        }
    }
}

//Converts RRGGBB hex string into ImVec4 format.
ImVec4 AppUI::hexToImVec4(const std::string& hexStr) {
    std::string hex = hexStr;

    //Fallback to white for incorrect input
    if (hex.length() != 6) {
        return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    }


    //Parse the R, G, and B hex pairs into integers
    int r, g, b;
    try {
        r = std::stoi(hex.substr(0, 2), nullptr, 16);
        g = std::stoi(hex.substr(2, 2), nullptr, 16);
        b = std::stoi(hex.substr(4, 2), nullptr, 16);
    }
    catch (...) {
        return ImVec4(1.0f, 1.0f, 1.0f, 1.0f); //Fallback on error
    }

    //ImGui needs values from 0.0f to 1.0f
    return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, 1.0f);
}


//Draws the application window
void AppUI::drawMainWindow() {
    //Force Imgui to SFML window
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);

    //Force the window to take up the whole screen
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);

    // Add flags to prevent the user from moving or collapsing it accidentally
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;

    ImGui::Begin("Route Planner", nullptr, windowFlags);
    
    float halfWidth = (ImGui::GetContentRegionAvail().x * 0.5f) - 10.0f;

    // --- DEPARTURE SEARCH ---

    ImGui::BeginChild("LeftColumn", ImVec2(halfWidth, 180));
    ImGui::PushID("DepSection");
    ImGui::Text("Departure:");
    
    //Departure search button
    //InputText returns true only when user types, so it runs only when needed
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 30.0f);
    if (ImGui::InputText("##SearchField", depSearchBuf, sizeof(depSearchBuf))) {
        sm.filterStops(depSearchBuf, filteredDepStops);
    }

    ImGui::SameLine();

    //Clean departure search button
    if (ImGui::Button("X##ClearDep", ImVec2(24, 0))) {
        depSearchBuf[0] = '\0';   //Empty the buffer
        filteredDepStops.clear(); //Hide the dropdown list
        departureStopID = -1;     //Unset the selected stop
    }

    //Selection search
    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        for (int stopId : filteredDepStops) {
            //If stopID is invalid, skip it for safety
            if (stopId < 0 || stopId >= static_cast<int>(sm.getStopsVector().size())) continue;
            
            const stop& s = sm.getStop(stopId);
            bool isSelected = (departureStopID == stopId);
            if (ImGui::Selectable(s.commonName.c_str(), isSelected)) {
                departureStopID = stopId;
                snprintf(depSearchBuf, sizeof(depSearchBuf), "%s", s.commonName.c_str());                
                depSearchBuf[sizeof(depSearchBuf) - 1] = '\0';
                sm.filterStops(depSearchBuf, filteredDepStops);
            }
        }
        ImGui::EndListBox();
    }
    ImGui::PopID(); // Matches DepSection

    ImGui::EndChild();

    ImGui::SameLine();

    // --- ARRIVAL SEARCH ---
    //Arrival is the same as departure, just changed variables

    ImGui::BeginChild("RightColumn", ImVec2(0, 180));
    ImGui::PushID("ArrSection");
    ImGui::Text("Arrival:");
    
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 30.0f);
    if (ImGui::InputText("##SearchField", arrSearchBuf, sizeof(arrSearchBuf))) {
        sm.filterStops(arrSearchBuf, filteredArrStops);
    }

    ImGui::SameLine();
    if (ImGui::Button("X##ClearArr", ImVec2(24, 0))) {
        arrSearchBuf[0] = '\0';
        filteredArrStops.clear();
        arrivalStopID = -1;
    }

    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        for (int stopId : filteredArrStops) {
            if (stopId < 0 || stopId >= static_cast<int>(sm.getStopsVector().size())) continue;
            const stop& s = sm.getStop(stopId);
            bool isSelected = (arrivalStopID == stopId);
            if (ImGui::Selectable(s.commonName.c_str(), isSelected)) {
                arrivalStopID = stopId;
                snprintf(arrSearchBuf, sizeof(arrSearchBuf), "%s", s.commonName.c_str());                
                arrSearchBuf[sizeof(arrSearchBuf) - 1] = '\0';
                sm.filterStops(arrSearchBuf, filteredArrStops);
            }
        }
        ImGui::EndListBox();
    }
    ImGui::PopID(); // Matches ArrSection

    ImGui::EndChild();

    ImGui::Separator();

    //Time selection
    drawTimeSelection();


    //Date dropdown
    ImGui::Text("Departure Date:");

    // The Combo box displays the currently selected label
    if (ImGui::BeginCombo("##DateCombo", dateLabels[selectedDateIndex].c_str())) {

        for (int i = 0; i < dateLabels.size(); ++i) {
            bool isSelected = (selectedDateIndex == i);

            // Draw the selectable item
            if (ImGui::Selectable(dateLabels[i].c_str(), isSelected)) {
                selectedDateIndex = i; // Update selection if clicked
            }

            // Keep focus on the selected item
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    

    //User cant go back in time behind 6AM (no data before 4AM today), ensure it by overwriting user
    if (selectedDateIndex == 0) { //If "Today" is selected, to prevent issues with night busses and in general time travelling
        auto now = std::chrono::system_clock::now();
        std::time_t now_c = std::chrono::system_clock::to_time_t(now);
        std::tm* localTime = std::localtime(&now_c);

        int currentHour = localTime->tm_hour;

        if (currentHour >= 6) {
            if (departureHour < 6) {
                departureHour = 6;
                departureMinute = 0;
            }
        }
    }

    //Drwas transfer logic
    ImGui::SliderInt("Max Transfers", &maxTransfers, 0, 10);

    // -------Find route button, results ---------

    if (ImGui::Button("Find Route", ImVec2(120, 40))) {
        if (departureStopID != -1 && arrivalStopID != -1) {
            //Prepare querry for Router
            JourneyQuerry querry;
            querry.departureStopID = departureStopID;
            querry.arrivalStopID = arrivalStopID;
            querry.depTimeHour = departureHour;
            querry.depTimeMin = departureMinute;
            querry.maxTransfers = maxTransfers;
            querry.depDate = dateValues[selectedDateIndex];
            
            currentRoute = router.routerQuerry(querry);
            searchCompleted = true;
            routeFound = !currentRoute.empty();
        }
    }
    ImGui::Separator();

    // -------- Results --------------
    if (searchCompleted) {
        if (!routeFound) ImGui::TextColored(ImVec4(1, 0, 0, 1), "No route found.");
        else {
            //Calculate total time
            int totalStartTime = currentRoute.front().depTime;
            int totalEndTime = currentRoute.back().arrTime;
            int totalMinutes = (totalEndTime - totalStartTime) / 60;

            ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f),
                "Total Travel Time: %d minutes (%d transfers)",
                totalMinutes, currentRoute.size() - 1);
            
            for (size_t i = 0; i < currentRoute.size(); ++i) {
                const auto& leg = currentRoute[i];
                   
                //Transfer block 
                if (i > 0) {
                    const auto& prevLeg = currentRoute[i - 1];

                    //Calculate walking time
                    int transferTime = (leg.depTime - prevLeg.arrTime) / 60;

                    //Safely grab the platform names (falling back to the stop name if it's missing0
                    std::string p1 = prevLeg.arrPlatformName.empty() ? prevLeg.arrStopName : prevLeg.arrPlatformName;
                    std::string p2 = leg.depPlatformName.empty() ? leg.depStopName : leg.depPlatformName;

                    
                    ImGui::Spacing();
                    ImGui::Indent(15.0f); 
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), // Grey color
                        "|  Transfer (%d min)", transferTime);
                    ImGui::Unindent(15.0f);
                    ImGui::Spacing();
                }

                ImGui::PushID(static_cast<int>(i));

                //Box for each leg
                ImGui::BeginChild("LegBox", ImVec2(0, 80), true);

                //Top row: Times and Vehicle
                ImGui::Text("%s - %s (%d min)",
                    intToHumanTime(leg.depTime).c_str(),
                    intToHumanTime(leg.arrTime).c_str(),
                    leg.journeyTime);                
                ImGui::SameLine();

                ImGui::TextColored(hexToImVec4(leg.routeColor), " | Line: %s -> %s",
                    leg.lineName.c_str(),
                    leg.headsign.c_str());

                //Bottom row: Stops
                ImGui::Text("From: %s", leg.depStopName.c_str());
                ImGui::Text("To:     %s", leg.arrStopName.c_str());

                ImGui::EndChild();
                ImGui::PopID();
            }
        }
    }



    ImGui::End();
}


void AppUI::drawTimeSelection(){
    ImGui::Text("Departure Time:");

    ImGui::PushItemWidth(160);
    //Hour input (0-23)
    if (ImGui::InputInt("Hour", &departureHour, 1)) { //Steps by 1 hour
        if (departureHour > 23) departureHour = 0;
        if (departureHour < 0) departureHour = 23;
    }

    ImGui::SameLine();

    //Minute input (0-59)
    if (ImGui::InputInt("Min", &departureMinute, 5)) { //Steps by 5 minutes
        if (departureMinute > 59) departureMinute = 0;
        if (departureMinute < 0) departureMinute = 55;
    }
}


