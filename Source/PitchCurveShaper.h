#pragma once
#include <array>
#include <vector>

struct CurvePoint { float x, y; }; // x = time 0..1, y = gain multiplier

enum class ShapeState { Idle, Attack, Sustain };

class PitchCurveShaper
{
public:
    static constexpr int NumPitches = 7;

    void  prepare  (double sampleRate) noexcept;
    void  setPitch (int pitchIndex) noexcept;
    float process  (float detection) noexcept; // returns gain multiplier

    // Editable curves — initialized from defaults, overwritten by UI later
    std::vector<CurvePoint> attackCurve;
    std::vector<CurvePoint> sustainCurve;

    static const std::array<std::vector<CurvePoint>, NumPitches> defaultAttackCurves;
    static const std::array<std::vector<CurvePoint>, NumPitches> defaultSustainCurves;
    static const std::array<float, NumPitches> attackDurationsMs;
    static const std::array<float, NumPitches> sustainDurationsMs;

private:
    float interpolate (const std::vector<CurvePoint>& curve, float t) const noexcept;

    ShapeState state         = ShapeState::Idle;
    float      phase         = 0.0f;
    float      attackPhaseInc  = 0.0f;
    float      sustainPhaseInc = 0.0f;
    double     sampleRate    = 44100.0;
    int        currentPitch  = 0;

    float lastDetection     = 0.0f;
    float cooldownRemaining = 0.0f;
    float cooldownSamples   = 0.0f;

    static constexpr float kDetectionThreshold = 0.05f;
    static constexpr float kCooldownMs         = 80.0f;
};
