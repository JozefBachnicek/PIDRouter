#include "AppUI.h"
#include "imgui.h"
#include "imgui-sfml.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Event.hpp>

//Initialize state in the constructor
AppUI::AppUI(Router& r, StopManager& s)
    : router(r), sm(s), departureStopID(0), arrivalStopID(0),
    maxTransfers(5), searchCompleted(false), routeFound(false) {
}

void AppUI::run() {
    sf::RenderWindow window(sf::VideoMode(1024, 768), "PID Route Finder");
    window.setFramerateLimit(60);
    ImGui::SFML::Init(window);

    ImGui::GetIO().FontGlobalScale = 2.0f;
    sf::Clock deltaClock;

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

void AppUI::drawMainWindow() {
    ImGui::Begin("Route Planner");

    // --- DEPARTURE SEARCH ---
    ImGui::PushID("Departure");
    ImGui::Text("Departure Stop:");
    ImGui::InputText("##Search", depSearchBuf, sizeof(depSearchBuf));

    // Create a scrolling list box that holds 5 items at a time
    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        std::string searchStr = depSearchBuf;
        for (const auto& stop : sm.stopsVector) {
            // Optional: skip technical points so users don't see them
            if (stop.locationType != 0 || stop.commonName.empty()) continue;

            if (containsIgnoreCase(stop.commonName, searchStr)) {
                bool isSelected = (departureStopID == stop.internalID);

                // Show the name and GTFS ID so you know which one it is
                std::string displayText = stop.commonName + " (" + stop.gtfsID + ")";

                if (ImGui::Selectable(displayText.c_str(), isSelected)) {
                    departureStopID = stop.internalID;
                    // Optional: Autofill the search box with the selected name
                    strncpy_s(depSearchBuf, stop.commonName.c_str(), sizeof(depSearchBuf) - 1);
                }
            }
        }
        ImGui::EndListBox();
    }
    ImGui::PopID();

    ImGui::Spacing(); // Add some breathing room

    // --- ARRIVAL SEARCH ---
    ImGui::PushID("Arrival");
    ImGui::Text("Arrival Stop:");
    ImGui::InputText("##Search", arrSearchBuf, sizeof(arrSearchBuf));

    if (ImGui::BeginListBox("##List", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) {
        std::string searchStr = arrSearchBuf;
        for (const auto& stop : sm.stopsVector) {
            if (stop.locationType != 0 || stop.commonName.empty()) continue;

            if (containsIgnoreCase(stop.commonName, searchStr)) {
                bool isSelected = (arrivalStopID == stop.internalID);
                std::string displayText = stop.commonName + " (" + stop.gtfsID + ")";

                if (ImGui::Selectable(displayText.c_str(), isSelected)) {
                    arrivalStopID = stop.internalID;
                    strncpy_s(arrSearchBuf, stop.commonName.c_str(), sizeof(arrSearchBuf) - 1);
                }
            }
        }
        ImGui::EndListBox();
    }
    ImGui::PopID();

    ImGui::Separator();
    ImGui::SliderInt("Max Transfers", &maxTransfers, 0, 10);

    // --- THE BUTTON ---
    if (ImGui::Button("Find Route", ImVec2(120, 40))) { // Made the button bigger too
        currentRoute = router.connectionScan(
            0, // Placeholder time
            departureStopID,
            arrivalStopID,
            maxTransfers
        );

        searchCompleted = true;
        routeFound = !currentRoute.empty();
    }

    ImGui::Separator();

    if (searchCompleted) {
        if (routeFound) {
            ImGui::Text("Route found with %zu legs!", currentRoute.size());
        }
        else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "No route found.");
        }
    }

    ImGui::End();
}


