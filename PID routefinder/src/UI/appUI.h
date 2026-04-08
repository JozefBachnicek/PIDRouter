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
    //Backend references
    Router& router;
    StopManager& sm;

    //UI State variables
    int departureStopID;
    int arrivalStopID;
    int maxTransfers;
    std::vector<connection> currentRoute;
    bool searchCompleted;
    bool routeFound;

    char depSearchBuf[128] = "";
    char arrSearchBuf[128] = "";

    //Internal drawing functions
    void drawMainWindow();
};

#endif // APP_UI_H