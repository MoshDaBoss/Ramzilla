# Ramzilla

## [⬇ Download Ramzilla.exe for Windows 11 (64-bit)](https://github.com/MoshDaBoss/Ramzilla/raw/refs/heads/main/dist/Ramzilla.exe)

Save the file, then double-click **Ramzilla.exe** in your Downloads folder. Everything is included in one file. No installation or administrator access is needed. Windows may show a warning because the executable is unsigned.

## Joe Joe’s 21st birthday

On the first launch, the birthday toast loops until you left-click Ramzilla. After the smoke clears, click for hearts, double-click for a roar, or drag and release to drop him. Right-click the pet or use its notification-area icon for settings, feeding, sleep, birthday replay and exit. Sound and launch at sign-in start disabled. The volume command cycles through 25%, 50%, 75% and 100%.

With Wander enabled, Ramzilla typically pauses for 3–6 seconds between trips. Walks last 6–10 seconds, with occasional 3–5 second runs. Other interactions and sleep can delay a trip.

Settings and birthday completion live in `%LOCALAPPDATA%\Ramzilla.ini`. Replay preserves completion. Launch at sign-in uses the current user's Run key only when toggled. Disable it before moving or deleting the executable. RAM reactions read system memory load and animate a pretend snack.

## Build and test

Install Visual Studio 2022 Desktop development with C++, a Windows SDK and CMake 3.20 or newer. Run from the checkout in PowerShell.

~~~powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
New-Item -ItemType Directory -Force dist
Copy-Item build/Release/Ramzilla.exe dist/
~~~

The Windows release workflow runs on push, pull request or manual dispatch. Successful runs upload **Ramzilla-Windows-x64** containing Ramzilla.exe. The built-in `--test` exercises memory thresholds and hysteresis, frame presence, birthday looping and recovery, hit testing, temporary settings round-trip, falling, and layered rendering for every pose.

The two original reference posters and brief are in Ramzilla_assets_and_such.zip. The production artwork uses a shared pixel drawing with pose and expression variants. Some frames repeat, including breathing and blink poses. The tumble rotates a birthday pose before the smoke frames. Confetti, extra mugs, speech and the beam are drawn at runtime. The 112 transparent PNGs correspond to the manifest in order. To regenerate the PNGs, indexed color resource and icon, run `node sprites.cjs` with ImageMagick's convert installed. These tools are unnecessary for normal builds. Keep the frame offsets in main.cpp synchronized with manifest changes.

## Validation limits

The bundled executable was cross-compiled with MinGW-w64 and tested under 64-bit Wine on Linux. The final build passed CTest and a fresh-profile interaction check covering the toast, click, drag, landing and restart. A 15-second normal-mode Wine sample including movement measured 4.2% of one CPU and 20,604 KiB process RSS. Windows idle CPU and working set remain unmeasured.

Before gifting, verify on Windows 11 with the intended monitor layout. Check tray replay and exit, click-through over another app, focus, mixed DPI, fullscreen hiding and recovery. Test sign-in startup only if desired. Measure idle CPU and working set there against the 0.5% and 10 MB targets. The cloud build has no native Windows test result yet.
