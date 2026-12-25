# City Emergency Response System (CERS)

C++17 backend (all data structures and algorithms) with a REST API, and a React + TypeScript console with a Leaflet map.

## Install (Windows, no Visual Studio needed)
1. Install MSYS2 from https://www.msys2.org, open **MSYS2 UCRT64** and run:
   `pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-make`
2. Add `C:\msys64\ucrt64\bin` to your Windows PATH.
3. Install Node.js 20 LTS or newer.
4. Close and reopen VS Code, then open this folder. Use a short path such as `C:\CERS`.

## Build, run, test (PowerShell, from the project folder)
```powershell
Set-ExecutionPolicy -Scope Process Bypass    # allows the scripts in this window only
.\scripts\setup.ps1      # npm dependencies (needs internet once)
.\scripts\build.ps1      # C++ and React
.\scripts\test.ps1       # C++ tests
.\scripts\start.ps1      # http://127.0.0.1:8080  (Ctrl+C stops it)
.\scripts\start.ps1 -Dev # development mode, http://127.0.0.1:5173
.\scripts\bench.ps1      # benchmarks on your PC
.\scripts\reset.ps1      # back up and clear saved data
```
REST end-to-end test (needs Python). It **resets the data**, so use a separate file:
```powershell
.\build\backend\cers_server.exe --data data\test.json     # window 1
python scripts\smoke_test.py                              # window 2
```
Without the scripts:
```powershell
cmake -S . -B build -G "MinGW Makefiles"; cmake --build build -j 4
cd frontend; npm ci; npm run build; cd ..
.\build\backend\cers_server.exe
```
Server options: `--port 8080 --data data/state.json --web frontend/dist`.

## Demonstration script
1. Overview: counts come from the backend.
2. Incidents: add a call, then **Simulate calls**. Watch the AVL tree rebalance.
3. Priority queue: **Age the queue**, then **Dispatch highest priority**.
4. Route planner: compare 0 to 99. Note travel time, nodes explored, execution time.
5. Road management: with an ambulance responding, close a road on its route and read the route changes.
6. Graph algorithms: close every road at junction 99 (Road management, "Roads at junction"), then run BFS and SCC.
7. Radio network: run Prim and Kruskal; the totals match.
8. Performance: run benchmarks. Settings: reset.

## Verification status (24 December 2026)
| Check | Result |
|---|---|
| C++ unit tests, Linux g++ 13 | 1564 of 1564 passed, also clean under AddressSanitizer and UBSan |
| `scripts/smoke_test.py` REST checks | all passed |
| 100 simultaneous incident requests | 100 unique IDs, none lost |
| React type-check and production build | passed |
| Headless Chromium: 12 screens and main workflows | no page errors (street tiles blocked in the test sandbox) |
| Windows cross-compile with MinGW-w64 | server, tests and benchmark compiled and linked |
| **Running on real Windows / MSYS2 UCRT64** | **not verified** |
| **PowerShell scripts** | **not executed** |
| Frontend unit tests | none written |

## Not included
- Google Maps: optional in the brief and not implemented. `frontend/src/maps/adapter.ts` only switches Leaflet tile providers.
- The old Qt app's Reports page: route history, HTML report export and ambulance search are gone. Incident CSV export is on the Incidents page.
- Old `cers_data.txt` files are not imported.
- No login or roles. The server listens on this computer only.

## Troubleshooting
| Problem | Fix |
|---|---|
| `g++`, `cmake` or `mingw32-make` not found | Add `C:\msys64\ucrt64\bin` to PATH and reopen VS Code |
| CMake says the generator does not match | Delete the `build` folder and build again |
| Port 8080 in use | `.\scripts\start.ps1 -Port 8090` |
| "Cannot reach the C++ backend" | Start the server; it must stay open |
| Cannot write `data/state.json` | Run from the project folder and check it is not read-only |
| Cannot overwrite `cers_server.exe` while building | Stop the running server first |
| Grey map without streets | Tiles need internet; the graph still works |
| `npm ci` fails | Check the internet connection, delete `frontend\node_modules`, retry |

## Layout
`backend/include/{models,structures,algorithms,services,api}`, `backend/src`, `backend/tests`, `backend/third_party` (cpp-httplib 0.18.3 and nlohmann/json 3.11.3, both MIT, licence notices in the files), `frontend/src`, `scripts`, `data`, `docs/REPORT.md` (and `.docx`).
