#ifndef APP_UI_H
#define APP_UI_H

#include "core/router.h"
#include "core/preprocessor.h"
#include <vector>

class AppUI {
public:
    //Constructor takes what it needs from backend
    AppUI(Router& router, StopManager& sm);

    //Only thing that UI needs
    void run();

private:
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

    std::vector<const stop*> filteredDepStops;
    std::vector<const stop*> filteredArrStops;

    int departureHour;
    int departureMinute;

    std::vector<std::string> dateLabels;  //What user sees
    std::vector<int> dateValues;            //What it actually is in YYYYMMDD format
    int selectedDateIndex;

    //Generating user date options at startup
    void generateDateOptions();

    void updateFilteredStops(const char* buffer, std::vector<const stop*>& targetList);

    //Screen drawing
    void drawMainWindow();
};

#endif // APP_UI_H