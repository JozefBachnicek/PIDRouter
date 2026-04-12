#include "AppUI.h"
#include "imgui.h"
#include "imgui-sfml.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Event.hpp>
#include <utils/parserUtils.h>

#include <string>
#include <unordered_set>

//Initialize state in the constructor
AppUI::AppUI(Router& r, StopManager& s)
    : router(r), sm(s), departureStopID(-1), arrivalStopID(-1),
    maxTransfers(5), searchCompleted(false), routeFound(false), departureHour(8), departureMinute(0) {
}

void AppUI::run() {
    sf::RenderWindow window(sf::VideoMode(1024, 768), "PID Route Finder");
    window.setFramerateLimit(60);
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
    ImFont* mainFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\arial.ttf", 20.0f, NULL, ranges);

    if (mainFont == nullptr) {
        //fallback
        printf("Font failed to load!");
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

//To be moved to stopmanager (to separate UI and stop/routing logic)
void AppUI::updateFilteredStops(const char* buffer, std::vector<const stop*>& targetList) {

    targetList.clear();


    // 1. Normalize the search query once (e.g., "Nádr" -> "nadr")

    std::string normSearch = stringUtils.normalizeString(buffer);

    if (normSearch.empty()) return;


    // To keep track of unique names in this specific search result

    std::unordered_set<std::string> seenNames;


    for (const auto& stop : sm.stopsVector) {

        if (stop.locationType != 0 || stop.commonName.empty()) continue;


        std::string normStop = stop.normalizedName;


        // 3. Search inside the normalized string

        if (normStop.find(normSearch) != std::string::npos) {


            // Only add if we haven't added a stop with this "Pretty Name" yet

            if (seenNames.find(stop.commonName) == seenNames.end()) {

                targetList.push_back(&stop);

                seenNames.insert(stop.commonName);

            }

        }


        if (targetList.size() > 50) break;

    }

}

void AppUI::drawMainWindow() {
    // 1. Force the window to the top-left corner of the SFML window
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);

    // 2. (Optional) Force the window to take up the whole screen
    // ImGui::SetNextWindowSize(ImVec2(1024.0f, 768.0f), ImGuiCond_Always);

    // 3. Add flags to prevent the user from moving or collapsing it accidentally
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;

    ImGui::Begin("Route Planner", nullptr, windowFlags);

    // --- DEPARTURE SEARCH ---
    ImGui::PushID("DepSection"); // Added PushID
    ImGui::Text("Departure:");
    
    //InputText returns true only when user types, so it runs only when needed
    if (ImGui::InputText("##SearchField", depSearchBuf, sizeof(depSearchBuf))) {
        updateFilteredStops(depSearchBuf, filteredDepStops);
    }

    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        for (const auto* stop : filteredDepStops) {
            bool isSelected = (departureStopID == stop->internalID);
            if (ImGui::Selectable(stop->commonName.c_str(), isSelected)) {
                departureStopID = stop->internalID;
                strncpy_s(depSearchBuf, stop->commonName.c_str(), sizeof(depSearchBuf) - 1);
                updateFilteredStops(depSearchBuf, filteredDepStops);
            }
        }
        ImGui::EndListBox();
    }
    ImGui::PopID(); // Matches DepSection

    ImGui::Spacing();

    // --- ARRIVAL SEARCH ---
    ImGui::PushID("ArrSection");
    ImGui::Text("Arrival:");
    
    if (ImGui::InputText("##SearchField", arrSearchBuf, sizeof(arrSearchBuf))) {
        updateFilteredStops(arrSearchBuf, filteredArrStops);
    }

    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        for (const auto* stop : filteredArrStops) {
            bool isSelected = (arrivalStopID == stop->internalID);
            if (ImGui::Selectable(stop->commonName.c_str(), isSelected)) {
                arrivalStopID = stop->internalID; 
                strncpy_s(arrSearchBuf, stop->commonName.c_str(), sizeof(arrSearchBuf) - 1);
                updateFilteredStops(arrSearchBuf, filteredArrStops);
            }
        }
        ImGui::EndListBox();
    }
    ImGui::PopID(); // Matches ArrSection

    ImGui::Separator();
    // ---- TIME SELECTION ------
    ImGui::Text("Departure Time:");


    ImGui::PushItemWidth(160);
    // Hour input (0-23)
    if (ImGui::InputInt("Hour", &departureHour, 1)) {
        if (departureHour > 23) departureHour = 0;
        if (departureHour < 0) departureHour = 23;
    }

    ImGui::SameLine(); // Puts the next item on the same line

    // Minute input (0-59)
    if (ImGui::InputInt("Min", &departureMinute, 5)) { //Steps by 5 minutes
        if (departureMinute > 59) departureMinute = 0;
        if (departureMinute < 0) departureMinute = 55;
    }
    ImGui::PopItemWidth();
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
            
            currentRoute = router.routerQuerry(querry);
            searchCompleted = true;
            routeFound = !currentRoute.empty();
        }
    }

    // -------- Results --------------
    if (searchCompleted) {
        if (!routeFound) ImGui::TextColored(ImVec4(1, 0, 0, 1), "No route found.");
        else {
            for (const auto& leg : currentRoute) {
                ImGui::PushID(leg.tripID + leg.depTime); // Unique ID for ImGui elements

                // Draw a nice bordered box for each leg
                ImGui::BeginChild("LegBox", ImVec2(0, 80), true);

                // Top row: Times and Vehicle
                ImGui::Text("%s - %s", intToHumanTime(leg.depTime).c_str(), intToHumanTime(leg.arrTime).c_str());
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), " | Vehicle: %s", leg.lineName.c_str());

                // Bottom row: Stops
                ImGui::Text("From: %s", leg.depStopName.c_str());
                ImGui::Text("To:   %s", leg.arrStopName.c_str());

                ImGui::EndChild();
                ImGui::PopID();
            }
        }
    }



    ImGui::End();
}


