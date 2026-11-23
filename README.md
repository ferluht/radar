# RADAR

Convolution reverb (VST3 / AU / Standalone, JUCE 8) with two built-in impulse responses: Dubna and Naro-Fominsk.
The picture is the LOOPA RADAR screen drawn on a tiny software canvas (`Source/Canvas.h`). Click the name to switch the impulse.

Build (macOS or Linux; needs CMake and a C++17 compiler, Xcode on macOS):

    git clone --recursive <this repo>
    cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"   # arch flag: macOS only
    cmake --build build --config Release -j8

Outputs are in `build/RADAR_artefacts/Release/`. macOS CI: `.github/workflows/build.yml`.
JUCE is GPLv3 / commercial: check the license before distributing binaries.

## Install (macOS)

`installer/make_pkg.sh` builds and produces `RADAR-installer.pkg` (VST3 -> /Library/Audio/Plug-Ins/VST3, AU -> /Library/Audio/Plug-Ins/Components, optional app).
Without an Apple Developer ID the pkg is unsigned: open it with right click -> Open (or System Settings -> Privacy & Security -> Open Anyway).
For AU in Logic after installing: `killall -9 AudioComponentRegistrar`, restart the DAW.

## Web version

`web/` is a static page (no build step): Web Audio `ConvolverNode` with the same two impulses (energy-normalised) and the plate drawn on canvas (`web/plate.js` is a port of `Source/Plate.cpp`).
Microphone access needs https (or localhost): `python3 -m http.server 8890 --directory web`, then open http://localhost:8890. Use headphones: with speakers the 100% wet reverb will feed back.
