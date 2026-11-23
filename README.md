# Naro-Fominsk Verb

Convolution reverb (VST3 / AU / Standalone, JUCE 8) with two built-in impulse responses: Dubna and Naro-Fominsk.
The picture is the LOOPA RADAR screen drawn on a tiny software canvas (`Source/Canvas.h`). Click the name to switch the impulse.

Build (macOS or Linux; needs CMake and a C++17 compiler, Xcode on macOS):

    git clone --recursive <this repo>
    cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"   # arch flag: macOS only
    cmake --build build --config Release -j8

Outputs are in `build/NaroFominskVerb_artefacts/Release/`. macOS CI: `.github/workflows/build.yml`.
JUCE is GPLv3 / commercial: check the license before distributing binaries.
