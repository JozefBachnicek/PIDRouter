#include <iostream>
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <cpr/cpr.h>

int main() {
    sf::RenderWindow window(sf::VideoMode(800, 600), "PID Routefinder");
    window.setFramerateLimit(60);
    ImGui::SFML::Init(window);

    std::string statusMessage = "Pripraveny.";

    sf::Clock deltaClock;
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) window.close();
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        ImGui::Begin("GTFS Downloader");
        ImGui::Text("Status: %s", statusMessage.c_str());

        if (ImGui::Button("Stiahnut testovacie data")) {
            statusMessage = "Stahujem...";
            // CPR test
            cpr::Response r = cpr::Get(cpr::Url{ "https://httpbin.org/get" });
            if (r.status_code == 200) statusMessage = "Data stiahnute uspesne!";
            else statusMessage = "Chyba pri stahovani.";
        }
        ImGui::End();

        window.clear();
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}