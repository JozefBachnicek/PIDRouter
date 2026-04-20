**Prague Public Transport Route Finder**

C++ Project, that uses Prague's open data in General Transit Feed Specification (GTFS) to allow user searching routes in Prague's public transport network using Connection Scan Algorithm. 
Supported on Windows and Linux (Ubuntu).

File structure:

- src/core - All the most importatnt source files.
- src/UI - everything needed for UI
- src/utils - various smaller things, such as small csv parser or text normaliser.
- assets - Open source font from Google fonts. (For Imgui to handle czech characters)

Documentation:
User docu - [Link](docs/User docu.md)
Program docu - [Link](docs/Program_docu.md)

For build:

Windows - straightforward via VS 2022
Linux - First run setup.sh, then 
cmake -B build -S . -G "Ninja"
cmake --build build