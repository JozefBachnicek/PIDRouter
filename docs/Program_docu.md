*The documentation structure is inspired by Rudolf Kryl’s “Jak psát dokumentaci zápočtového programu“ – link here https://ksvi.mff.cuni.cz/~kryl/dokumentace.htm/*

## Brief problem description:
PID Route Finder is (apart from data downloading) offline public transit routing application for Prague and Central Bohemian Region. It automatically downloads and processes raw GTFS (General Transit Feed Specification) data from PID (Pražská Integrovaná Doprava) to allow users to search for the fastest connections between any two stops. It features GTFS data processing, routing engine and a hardware-accelerated GUI.

## Detailed problem specification:
PID on its website (https://pid.cz/o-systemu/opendata/) provides freely available data in GTFS format, containing everything needed for routing apps (like this). They are provided as a zip file with (at time of writing) 20 files. Not everything is essential, more on that in data section.

Those data are in GTFS format, which is basically a CSV file. Those files are also large, all the ones I use together are roughly 110 MB when extracted. The router therefore needs them preprocessed in such a way, that working with them is as fast as possible. All times are converted into seconds, most of the string IDs from GTFS are converted to internal integers identificators (as usually the main identificator is a string). Especially, a vector of all connections from stop A to stop B has to be made for the routing logic itself (See more in routing logic)

The router itself works based on the Connection Scan Algorithm, which scans all connections from point A to B, sorted by their departure and finds the earliest arrival to user given stop, then backtracks to reveal the whole journey – more in section about algorithms. 

Interaction with this router and its preprocessed data is handled by an UI, which both takes users input to router and returns routers output in visually appealing way - see more in user documentation, how it looks, or test it yourself. 

## Prerequisites
- C++ 20 standard
- Libraries: SFML (for window management), ImGui (for GUI), CPR (for HTTP calls).

## Data files, data structures
### Naming conventions
Derived from GTFS conventions and Connection Scan Algorithm.
- Platform – a place where passengers board/exit the bus
- Node – A set of all the platforms, that are (usually) referred to by one name and people commonly transfer between its platforms
- Stop - In this project, a stop is a platform with a nodeID, by which all platforms can be grouped
- Connection – A single movement made by a vehicle from stop A to stop B at given departure/arrival times. 
- Route – also known as line, such as metro line A, eg. name for reoccuring sequence of connections
- Trip – A unique vehicle running a route.
- Service - Dictates to a trip, when it is running.

### Data structures
For each of those terms there is a struct (Stop, Trip, Connection, Route, Service, ServiceException), see preprocessor.h.
They all have their data (or needed part of it) from GTFS specification. 
They are all placed inside a Manager class (StopManager for Stops, TransitManager for rest). Each of them holds a vector of the objects needed (eg is the permanent owner), so internalIDs are just locations in this vector for accessing all of them if needed. 

Connections are the main reason for this, since there is ~1.6 million of them, and need to be stored sequencially for CSA.
Connection is a struct of integers with dep/arr time and stopId (internal IDs, not GFTS ones) and with internal tripID for vehicle identfication.

The interface between UI and router is handled this way; router takes a JourneyQuerry struct (with time, dep/arr stops...) and returns a vector of JourneyLeg structs, see router.h.

### GTFS files (eg. the input from PID) 
for more, see official GTFS documentation
	
- stops.txt – Contains all the information for each platform/technical points. Each line is saved as separate stop object.
- calendar.txt – Has its service IDs, each service has here the data about when it runs (per days of week).
- calendar_dates.txt – Handles exceptions in services from calendar.txt (such as holidays)
- routes.txt – Contains all the information about a route (name, color…)
- trips.txt – Has its unique id, is paired to a service and a route, has its direction etc.
- stop_times.txt – Contains data about every vehicle movement at each stop (vehicle trip id, arrival/departure time, is for passengers to board/disembark). Ordered in a way, that each vehicle trip from start to end has its stops in order and uninterrupted. Connections and connections vector are built from this file.
- *(Not used) transfers.txt – contains more detailed transfer times at railway stations and between selected trips. *

## Control data
Control data isn't provided by myself, you can use any other public routing engine such as PID Lítačka, Google Maps, idos.cz etc. There might be some small differences due to transfer logic, see 'Known Issues/Possible Improvements' at the end.

## Program structure by relevant classes and files
- FileManager (src/DataHandler.cpp/.h): Downloads data using CPR, unzipps files, provides file paths for preprocessing.
- StopManager (src/preprocessing.cpp/.h): From stops.txt location given by FileManager loads data into Stop structs. 
- TransitManager: From FileManager paths loads all data related to transit itself into ints respective structs – Routes, Trips, Calendar/CalendarExceptions, Connections. Also saves and loads connections vector into a binary file (shorting load times). <br>
Why bothering with binary? There are roughly 1.6 million lines in stop_times.txt, parsing it takes 10+ seconds, by loading from binary, the connections load time is negligible. 
- Parser (src/utils/ParserUtils.h): Used to quickly extract string_views from the csv formatted GTFS files, so loading methods of Stop/Transit manager can work with it quickly – it is called roughly 15 million times in preprocessing, so it has to be fast. 
- Router: (src/router.cpp/.h) The CSA implementation, that uses the preprocessed data, takes a RouterQuery object and outputs JourneyLeg structs.
- AppUI: (UI/appUI.cpp/.h) An ImGui/SFML frontend that interacts with backend using the RouterQuerry to JourneyLeg vector interface.

## Program lifecycle
1. FileManager makes HTTP request to PID, if new data is available, it is downloaded and extracted.
2. Stop/TransitManager loads data from .txt/.bin files using Parser.
3. Router is initialized based on preprocessed data.
4. AppUI takes over with its loop. 
5. AppUI processes query, submits it to Router, processes its output.

## Algorithm used
The only non-trivial algorithm used is the Connection Scan Algorithm, in short CSA, which handles the routing logic itself. It consists of 2 parts – forward scan and backtracking, taking a vector of all available connections. It results in a vector of connection, that are further processed into JourneyLegs structs, which group connections into a way humans know public transport – time and stop when/where they board/disembark the bus and information about the vehicle itself.
### Scan itself
The scan relies on the fact, that we have a vector of all connections sorted by departure time. As a result, we can have the best arrival time saved for each platform, also separated by number of different vehicles used to get there (to enable transfer limitations). 

We save the earliest known arrival time to platform (stopArrTime in code) and the connection we used to get there (for backtracking, stopArrConn in code). Eg. each stop has an entry in both those structures for each vehicle used possibility (transferlimit + 2, we need 0 for departure stop).

Why it works? By going through connections iteratively, we first check if the connection is running on the query date (see more lower). If it doasnt run, we skip it, else when we see a connection from a stop, we know the best arrival time from all the previous connections, therefore, we can ask the question “Can we board the connection (both regarding time and transfer count/time)? Will we arrive at the arrival platform of the connection faster than what was found before?”.

### Backtracking
First, we find the platform of the query arrival stop, where we can be the fastest.

Then, using the StopArrConn in the code, we get the connection we used to arrive there and TripID (the vehicle). Then we follow the stopArrconn and tripID, until we see that TripID of the connection changed. That tells us to lower the transfer count (to accurately follow the stopArrConn vector) and continue with one less transfer used. This continues until we arrive at the original departure stop. 

### How to know if connection is running for the user query?
Each connection has its tripID. When a query is submitted, we get day of the week. Before the scan itself, for each tripID (note that those are ints from 0 to ~90000) we get its service ID, from which we get the service object and its exceptions. From there we get the information if the journey is running or not. As a result, checking if connection runs during the scan itself is only O(1)

### Night time journeys problematic
In case user searches between 0:00 and -+ 5:00 in the morning, we arrive at an issue with GTFS format with night time data. There, you have day connections, like normal, night connections run afterwards, using times beyond the common 24h, being a part of the previous day. 
Eg. night bus departing on Tuesday at 1:05:00 is saved as departing on Monday at 25:05:00.

As a result, using data just for the user given day wouldn’t work, as the night time connections wont be found (we need data from the day before).


To fix this, given user has searched for departure in the night/early morning (0:00 – 5:59), we use a two pointer system, with the time based on the yesterdays (relative to query date) connections, the departures time for connections for the querry given days are moved upward by 86400 seconds = one day, and a virtual connection id is created, for todays connections, it is moved by the size of connections vector (that one is for backtracking to identify the day correctly). This way, we can mostly solve the night problematic (and since this is allowed only for search after midnight, we cant get negative time).
This solution doesn’t work for the case, when user wants to travel from Monday evening to somewhere, where he can get only by first Tuesday daytime connections (since router only loads time for today and if needed, yesterday), however this is rare enough case, that even official PID Lítačka app doesnt cover it. (In fact, in the Lítačka app, you cant search for departure between 0:00 to 4:00, at least during the day).  

## Other algorithms considered
Before starting the programming part, I read a bit about graph oriented solutions, such as Dijkstra’s and its variants and about RAPTOR algorithm. However, Connection Scan Algorithm impressed me in a way, that it looked quite simple to work with, and also its effectivity largely relies on efficient implementation, making it interesting to see how well it works in C++.

## Known issues/possible improvements
- Primitive transfer logic: Current version of transfers is only a primitive one, adding a constant time penalty for each transfer (not considering station layout, walking distance…). The easily available data from transfers.txt isn’t that useful as well (only railway stations have a separate constant + fixxed connections for regional busses).
Therefore, transfer times might be inaccurate compared to more mainstream routers. As a result, some transfer times can be unrealistically long or short. 
A special case are short transfers at the pair of stops Anděl/Na Knížecí, which the dataset considers a single node (as they both are used to transfer to Anděl metro station) and can lead to unrealistic A -> Anděl -> Na Knížecí -> B trips. (other known example is “Václavské Náměstí / Můstek”).  
- Accessibility/bikes allowed toggles aren’t implemented.
- Search by arrival - it is basically just the connection scan going backwards from arrival stop and arrival time (and I personaly never use it, so hard to find a reason to implement it). 
- Multiple options to select from: Probably the first thing that would be implemented further, the backend from router is there for it (well, I would make it take a vector of querys and return a vector of JourneyLeg vectors for output), it is mostly modifying the UI so it works better with multiple routes, that discouraged me from it.
- Unresponsivity bug: After “long start”, eg. after new data is downloaded, the UI window can sometimes act unresponsive. Minimizing and opening the window fixes this bug, wasnt able to fix this.
- Airport destination bug: Font isn’t supporting airplane emoji, that PID uses for the airport stop headsign.

## Final words
This was definitely an interesting, although at moments quite annoying project for c++ – the GTFS format can be quite annoying to deal with, other than that it was fine, and it made me to stay in problematic of public transport for my bachelors thesis.
