#include "appUI.h"
#include "imgui.h"
#include "imgui-SFML.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Event.hpp>
#include <utils/parserUtils.h>
#include <utils/timeutils.h>

#include <string>
#include <unordered_set>
#include <chrono>
#include <ctime>
#include <algorithm>

//Initialize state in the constructor
AppUI::AppUI(Router& r, StopManager& s)
    : router(r), sm(s), departureStopID(-1), arrivalStopID(-1),
    maxTransfers(5), searchCompleted(false), routeFound(false), 
    departureHour(8), departureMinute(0), departureSecond(0), selectedDateIndex(0) {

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

//Draws the application window
void AppUI::drawMainWindow() {
    //Force Imgui to SFML window
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);

    //Force the window to take up the whole screen
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);

    // Add flags to prevent the user from moving or collapsing it accidentally
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;

    ImGui::Begin("Route Planner", nullptr, windowFlags);
    
    // Give the boxes a little less width to make room for a swap button in the middle
    float boxWidth = (ImGui::GetContentRegionAvail().x - SWAPBUTTONX) * 0.5f; //half minus button size

    // --- DEPARTURE SEARCH ---
    DrawStopSearchBox("LeftColumn", "Departure", ImVec2(boxWidth, 180),
        depSearchBuf, sizeof(depSearchBuf),
        filteredDepStops, departureStopID, sm);

    ImGui::SameLine();
    drawSwapButton();
    ImGui::SameLine();

    // --- ARRIVAL SEARCH ---
    DrawStopSearchBox("RightColumn", "Arrival", ImVec2(0, 180),
        arrSearchBuf, sizeof(arrSearchBuf),
        filteredArrStops, arrivalStopID, sm);

    ImGui::Separator();

    drawTimeSelection();   //Time selection
    drawDateSelection();    //Date dropdown

    //User cant go back in time behind data (no data before 4AM today), ensure it by overwriting user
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
    
    //Draws the slider for transfers
    if (ImGui::SliderInt("Max Transfers", &maxTransfers, 0, 10)) {
        searchCompleted = false;
        currentRoute.clear();
    }

    ImGui::Separator();
    drawFindButton(); //Draws find button, creates the querry
    ImGui::SameLine();
    if (!currentRoute.empty()) {
        drawNextRouteButton();
    }
    ImGui::Separator();

    //Draw results
    drawResults();
    
    ImGui::End();
}

void AppUI::DrawStopSearchBox(
    const char* childId,
    const char* label,
    ImVec2 size,
    char* searchBuf,
    size_t bufSize,
    std::vector<int>& filteredStops,
    int& selectedStopID,
    StopManager& sm)
{
    ImGui::BeginChild(childId, size);
    ImGui::PushID(childId); //Using childId as the unique ID string
    ImGui::Text("%s:", label);

    // Search Input
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 30.0f);
    if (ImGui::InputText("##SearchField", searchBuf, bufSize)) {
        sm.filterStops(searchBuf, filteredStops);
    }

    ImGui::SameLine();

    // Clear Button
    if (ImGui::Button("X##Clear", ImVec2(24, 0))) {
        searchBuf[0] = '\0';
        filteredStops.clear();
        selectedStopID = -1;

        searchCompleted = false;
        currentRoute.clear();
    }

    // ListBox Selection
    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        for (int stopId : filteredStops) {
            if (stopId < 0 || stopId >= static_cast<int>(sm.getStopsVector().size())) continue;

            const stop& s = sm.getStop(stopId);
            bool isSelected = (selectedStopID == stopId);

            if (ImGui::Selectable(s.commonName.c_str(), isSelected)) {
                selectedStopID = stopId;
                snprintf(searchBuf, bufSize, "%s", s.commonName.c_str());
                searchBuf[bufSize - 1] = '\0';
                sm.filterStops(searchBuf, filteredStops);

            }
        }
        ImGui::EndListBox();
    }

    ImGui::PopID();
    ImGui::EndChild();
}

void AppUI::drawSwapButton() {
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 25.0f);

    if (ImGui::Button("<->##SwapButton", ImVec2(40, 30))) {
        //swap internal IDS
        std::swap(departureStopID, arrivalStopID);

        //swap user typed texts
        std::swap(depSearchBuf, arrSearchBuf);

        //swap filtered stops
        std::swap(filteredDepStops, filteredArrStops);

        //Invalidate
        searchCompleted = false;
        currentRoute.clear();
    }
}

void AppUI::drawTimeSelection(){
    ImGui::Text("Departure Time:");

    ImGui::PushItemWidth(160);
    //Hour input (0-23)
    if (ImGui::InputInt("Hour", &departureHour, 1)) { //Steps by 1 hour
        if (departureHour > 23) departureHour = 0;
        if (departureHour < 0) departureHour = 23;

        searchCompleted = false;
        currentRoute.clear();
    }

    ImGui::SameLine();

    //Minute input (0-59)
    if (ImGui::InputInt("Min", &departureMinute, 5)) { //Steps by 5 minutes
        if (departureMinute > 59) departureMinute = 0;
        if (departureMinute < 0) departureMinute = 55;

        searchCompleted = false;
        currentRoute.clear();
    }
}

void AppUI::drawDateSelection() {
    ImGui::Text("Departure Date:");

    // The Combo box displays the currently selected label
    if (ImGui::BeginCombo("##DateCombo", dateLabels[selectedDateIndex].c_str())) {

        for (int i = 0; i < dateLabels.size(); ++i) {
            bool isSelected = (selectedDateIndex == i);

            // Draw the selectable item
            if (ImGui::Selectable(dateLabels[i].c_str(), isSelected)) {
                selectedDateIndex = i; // Update selection if clicked
                searchCompleted = false;
                currentRoute.clear();
            }

            // Keep focus on the selected item
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }

        ImGui::EndCombo();
    }
}

//Prepares the querry for Router
JourneyQuerry AppUI::createQuerry(int h, int m, int s) {
    JourneyQuerry querry;
    querry.departureStopID = departureStopID;
    querry.arrivalStopID = arrivalStopID;
    querry.depTimeHour = h;
    querry.depTimeMin = m;
    querry.depTimeSec = s;
    querry.maxTransfers = maxTransfers;
    querry.depDate = dateValues[selectedDateIndex];

    return querry;
}

void AppUI::drawFindButton() {
    if (ImGui::Button("Find Route", ImVec2(120, 40))) {
        if (departureStopID != -1 && arrivalStopID != -1) {           
            currentRoute = router.routerQuerry(createQuerry(departureHour, departureMinute, departureSecond));
            searchCompleted = true;
            routeFound = !currentRoute.empty();
        }
    }
}

void AppUI::drawNextRouteButton() {
    if (ImGui::Button("Next Route", ImVec2(120, 40))) {
        if (departureStopID != -1 && arrivalStopID != -1) {
            int startTime = currentRoute[0].depTime + 1;  //time in seconds
            
            auto [h, m, s] = intToNumbers(startTime);

            currentRoute = router.routerQuerry(createQuerry(h,m,s));
            searchCompleted = true;
            routeFound = !currentRoute.empty();
        }
    }
}

void AppUI::drawResults() {
    //No search, nothing to draw
    if (!searchCompleted) {
        return;
    }
    
    //No route - just that nothing was found
    if (!routeFound) {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "No route found.");
        return;
    }
    
    //Route was found - do somthing
    //Calculate total time
    int totalStartTime = currentRoute.front().depTime;
    int totalEndTime = currentRoute.back().arrTime;
    int totalMinutes = (totalEndTime - totalStartTime) / 60;

    ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f),
        "Total Travel Time: %d minutes (%d transfers)",
        totalMinutes, static_cast<int>(currentRoute.size() - 1));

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
        //Make it with height for 3 lines of text.
        float lineH = ImGui::GetTextLineHeightWithSpacing();
        ImGuiStyle& style = ImGui::GetStyle();
        // Add frame padding and spacing between items to make the box roomy enough.
        float boxHeight = lineH * 3.0f + style.FramePadding.y * 2.0f + style.ItemSpacing.y * 2.0f;
        ImGui::BeginChild("LegBox", ImVec2(0.0f, boxHeight), true);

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
