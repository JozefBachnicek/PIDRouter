**Prague Public Transport Route Finder**

C++ Project, that uses Prague's open data in General Transit Feed Specification (GTFS) to allow user searching routes in Prague's public transport network using Connection Scan Algorithm. 
Supported on Windows and Linux.

File structure:
src/core - All the most importatnt source files.
src/UI - everything needed for User Interface
src/utils - various smaller things, such as small csv parser or text normaliser.

Documentation:
User docu - todo
Pragram docu - todo

For build (old):

Windows - straightforward via VS 2022
Linux - First run setup.sh, then 
cmake -B build -S . -G "Ninja"
cmake --build build