#pragma once
#include "JuceHeader.h"

namespace PixelSprites
{
    // Pitcher: 16 wide x 20 tall, scale 2 -> 32x40 rendered pixels
    // Position to centre in the 54x54 left sprite box: x=15, y=66
    void drawPitcher (juce::Graphics& g, int x, int y, int scale = 2);

    // Glove:   14 wide x 13 tall, scale 2 -> 28x26 rendered pixels
    // Position to centre in the 54x54 right sprite box: x=655, y=73
    void drawGlove   (juce::Graphics& g, int x, int y, int scale = 2);
}
