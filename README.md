# Prague Public Transport Route Finder

C++ Project, that uses Prague's open data in General Transit Feed Specification (GTFS) to allow user searching routes in Prague's public transport network using Connection Scan Algorithm with help of custom UI.  
Supported on Windows and Linux (Ubuntu).

File structure:

- `src/core` - All the most importatnt source files.
- `src/UI` - everything needed for UI
- `src/utils` - various smaller things, such as small csv parser or text normaliser.
- `assets` - Open source font from Google fonts. (For Imgui to handle czech characters)

Documentation:
User docu - [Link](docs/User docu.md)
Program docu - [Link](docs/Program_docu.md)

## Build Instructions

### Windows
Building on Windows is automated via **Visual Studio 2022**.
1. Open the root project folder in Visual Studio 2022.
2. Allow the internal CMake engine to configure the project automatically.
3. Select your target (e.g., `x64-Debug`) and click Build/Run.

### Linux (Ubuntu / WSL)
To build via the Linux terminal, first install the required system libraries using `setup.sh`, then compile using CMake and Ninja:

```bash
# 1. Install required system dependencies
./setup.sh

# 2. Configure the CMake project
cmake -B build -S . -G "Ninja"

# 3. Compile the application
cmake --build build