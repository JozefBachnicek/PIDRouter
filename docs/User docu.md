# Pid routefinder
### What is this app?
This app gives user the possibility to look up connections from stop to stop in public transport system of Prague and Central Bohemian Region, using open data available at Pražská Integrovaná Doprava (aka PID) website (https://pid.cz/o-systemu/opendata).

### How to build and run the app?
#### Windows 11
On Windows, the project can be built using Visual Studio 2022.
#### Linux (Fedora, Ubuntu)  
On Linux, First run setup.sh, then run
cmake -B build -S . -G "Ninja" 
cmake --build build 

#### How to use the app?
After starting the app, you may have to wait ~20 seconds, if it is the first start of the day (after ~ 4AM). That is because a new dataset is downloaded and processed. Later startups are at most 5 seconds. 

![Before search](userdoc1.png "Title")
 
On picture above, we see the homepage and the red numbers used below for explaing the usage of the app:
1.	Departure search box: user types there the stop he wants to travel from. The text is processed in a way user doesnt have to worry about upper/lower case and special czech characters.
2.	Arrival search box: same as 1., just for arrival.
3.	Clean departure button: Pressing this button cleans the departure search bar
4.	Clean Arrival button: Pressing this button cleans the arrival search bar
5.  A swap button, that swaps arrivals and departures.
6.	Departure search tips: Here, 5 stops that contain the substring given by user in departure box will be shown
7.	Arrival search tips: Same as 5, just for arrivals.
8.	Time selection: User can either type number inside the boxes (non-numerical typing will be replaced by last valid number) or use the plus/minus buttons to change h/min by 5.
9.	User can search in the next 10 days, including today.
10.	User can change the maximal number of transfers.
11.	By pressing this button, if a valid stop is at 1. and 2., a search for route from stop at 1. to stop at 2. is conducted.

![After search](userdoc2.png "Title")

After search concludes, it either:
A)	Prints „No route found“, if no route was found.
B)	Prints the found journey, as shown below. The routes provides:
 .	Total travel time
 .	Transfer count
 .	For each vehicle its departure and arrival time and stop, travel time, line and direction
 .	Transfer time between stops
 
 
