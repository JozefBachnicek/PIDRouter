#ifndef APP_UI_H
#define APP_UI_H

#include "core/router.h"
#include "core/preprocessor.h"
#include <vector>
#include <string>
#include "imgui.h"

class AppUI {
public:
    //Constructor takes what it needs from backend
    AppUI(Router& router, StopManager& sm);

    //Only thing that UI needs
    void run();

private:
    //Constants
    const float SWAPBUTTONX = 50.0f;
    
    //Routing logic backend references
    Router& router;
    StopManager& sm;

    StringUtils stringUtils;

    //UI State variables
    int departureStopID;
    int arrivalStopID;
    int maxTransfers;
    std::vector<JourneyLeg> currentRoute;
    bool searchCompleted;
    bool routeFound;

    char depSearchBuf[128] = "";
    char arrSearchBuf[128] = "";

    //stores internal IDs, not stops themselves
    std::vector<int> filteredDepStops;
    std::vector<int> filteredArrStops;

    int departureHour;
    int departureMinute;
    int departureSecond;

    std::vector<std::string> dateLabels;  //What user sees
    std::vector<int> dateValues;            //What it actually is in YYYYMMDD format
    int selectedDateIndex;

    //Generating user date options at startup
    void generateDateOptions();

    //Converts a colors code from RRGGBB to the imgui format
    ImVec4 hexToImVec4(const std::string& hexStr);

    //Screen drawing
    void drawMainWindow();

    //-----------------All the drawing helpers--------------------
    
    void DrawStopSearchBox(
        const char* childId,
        const char* label,
        ImVec2 size,
        char* searchBuf,
        size_t bufSize,
        std::vector<int>& filteredStops,
        int& selectedStopID,
        StopManager& sm
    );
    void drawSwapButton(); //Swaps departure and arrival
    
    void drawTimeSelection(); //Draws the hours and minutes selection
    void drawDateSelection(); //Draws the day selection

    JourneyQuerry createQuerry(int h, int m, int s);  //Creates the querry for given time, using AppUIs saved data
    void drawFindButton();    //Button for user to call a querry

    void drawResults();         //Drawing results
    
    void drawNextRouteButton();         //Calling the next departure route
};

#endif // APP_UI_H