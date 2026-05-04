#pragma once
#include "PitchCurveShaper.h"
#include "JuceHeader.h"

class KnuckleballMode
{
public:
    void  prepare (double sampleRate) noexcept;
    float process (double barPhase, float chaos) noexcept;
    void  onNewBar (float chaos) noexcept; // randomizes curve for next bar

private:
    float interpolate (const std::vector<CurvePoint>& curve, float t) const noexcept;

    // Base wacky curve — chaotic but musical, defined over one bar (0..1)
    static const std::vector<CurvePoint> baseCurve;

    std::vector<CurvePoint> activeCurve;
    double lastBarPhase = 0.0;
    juce::Random random;
};
