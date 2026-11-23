#pragma once
#include <juce_graphics/juce_graphics.h>

// An engineering plate in the style of a pre-war technical journal: paper, black ink, hatched sections,
// dimension lines, numbered figures and a caption. Logical size kPlateW x kPlateH.
constexpr int kPlateW = 720, kPlateH = 500;

struct DomeInfo { float cx, cy, r, gy; };        // where the sound rings start (Fig. 1)
DomeInfo plateInfo (int which);                  // which: 0 = Dubna, 1 = Naro-Fominsk
void drawPlate (juce::Graphics&, int which);
