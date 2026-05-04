#include "PitchCurveShaper.h"
#include <algorithm>

// Attack curves: gain shape from transient hit to end of attack window
// Pitches: Fastball, Curveball, Knuckleball, Slider, Sweeper, 2-Seam, Changeup
const std::array<std::vector<CurvePoint>, PitchCurveShaper::NumPitches>
PitchCurveShaper::defaultAttackCurves
{{
    {{ {0.0f,1.0f}, {0.08f,2.8f}, {0.35f,1.6f},{1.0f,1.0f} }}, // Fastball: explosive punch, fast settle
    {{ {0.0f,1.0f}, {0.4f,1.5f}, {0.8f,2.5f}, {1.0f,2.2f} }}, // Curveball: builds dramatically into hit
    {{ {0.0f,1.5f}, {0.25f,0.6f},{0.5f,2.2f}, {0.75f,0.7f},{1.0f,1.8f} }}, // Knuckleball: wild
    {{ {0.0f,1.0f}, {0.08f,2.6f},{0.4f,1.8f}, {1.0f,1.0f} }}, // Slider: hard attack
    {{ {0.0f,1.0f}, {0.3f,1.5f}, {0.7f,2.4f}, {1.0f,1.8f} }}, // Sweeper: gradual powerful build
    {{ {0.0f,1.0f}, {0.04f,3.0f},{0.25f,1.7f},{1.0f,1.0f} }}, // 2-Seam: sharpest attack of all
    {{ {0.0f,1.0f}, {0.2f,2.0f}, {0.6f,1.5f}, {1.0f,1.0f} }}, // Changeup: fastball feel, slower
}};

// Sustain curves: gain shape through the tail after the attack window
const std::array<std::vector<CurvePoint>, PitchCurveShaper::NumPitches>
PitchCurveShaper::defaultSustainCurves
{{
    {{ {0.0f,1.0f}, {0.3f,0.5f}, {1.0f,0.15f} }},                            // Fastball: sharp tail cut
    {{ {0.0f,1.0f}, {0.15f,0.6f},{0.4f,0.2f}, {1.0f,0.05f} }},             // Curveball: dramatic drop off cliff
    {{ {0.0f,1.0f}, {0.2f,0.4f}, {0.5f,0.9f}, {0.8f,0.3f}, {1.0f,0.6f} }},// Knuckleball: wobbly decay
    {{ {0.0f,1.0f}, {0.55f,0.9f},{0.75f,0.2f},{1.0f,0.05f} }},             // Slider: holds then late cliff
    {{ {0.0f,1.0f}, {0.25f,0.7f},{0.6f,0.2f}, {1.0f,0.05f} }},             // Sweeper: wide dramatic sweep
    {{ {0.0f,1.0f}, {0.35f,0.6f},{0.65f,0.2f},{1.0f,0.05f} }},             // 2-Seam: fast tight tail
    {{ {0.0f,1.0f}, {0.5f,0.6f}, {1.0f,0.2f} }},                            // Changeup: slower softer decay
}};

// Attack window durations per pitch (ms) — Changeup is slowest
const std::array<float, PitchCurveShaper::NumPitches>
PitchCurveShaper::attackDurationsMs {{ 30.0f, 50.0f, 40.0f, 30.0f, 45.0f, 25.0f, 60.0f }};

// Sustain window durations per pitch (ms)
const std::array<float, PitchCurveShaper::NumPitches>
PitchCurveShaper::sustainDurationsMs {{ 250.0f, 350.0f, 300.0f, 300.0f, 350.0f, 280.0f, 350.0f }};

void PitchCurveShaper::prepare (double sr) noexcept
{
    sampleRate        = sr;
    cooldownSamples   = kCooldownMs * 0.001f * float (sr);
    cooldownRemaining = 0.0f;
    setPitch (currentPitch);
    state = ShapeState::Idle;
    phase = 0.0f;
}

void PitchCurveShaper::setPitch (int index) noexcept
{
    currentPitch   = index;
    auto i         = static_cast<size_t> (index);
    attackCurve    = defaultAttackCurves[i];
    sustainCurve   = defaultSustainCurves[i];
    float atkMs    = attackDurationsMs[i];
    float susMs    = sustainDurationsMs[i];
    attackPhaseInc  = 1.0f / float (atkMs  * 0.001 * sampleRate);
    sustainPhaseInc = 1.0f / float (susMs  * 0.001 * sampleRate);
}

float PitchCurveShaper::interpolate (const std::vector<CurvePoint>& curve, float t) const noexcept
{
    if (curve.empty())           return 1.0f;
    if (t <= curve.front().x)   return curve.front().y;
    if (t >= curve.back().x)    return curve.back().y;

    for (size_t i = 1; i < curve.size(); ++i)
    {
        if (t <= curve[i].x)
        {
            float span  = curve[i].x - curve[i - 1].x;
            float alpha = (span > 0.0f) ? (t - curve[i - 1].x) / span : 0.0f;
            return curve[i - 1].y + alpha * (curve[i].y - curve[i - 1].y);
        }
    }
    return 1.0f;
}

float PitchCurveShaper::process (float detection) noexcept
{
    // Rising edge detection with cooldown — prevents rapid retriggering on sustained audio
    bool risingEdge = (detection > kDetectionThreshold && lastDetection <= kDetectionThreshold);
    lastDetection = detection;

    if (cooldownRemaining > 0.0f)
        cooldownRemaining -= 1.0f;

    if (risingEdge && cooldownRemaining <= 0.0f)
    {
        state             = ShapeState::Attack;
        phase             = 0.0f;
        cooldownRemaining = cooldownSamples;
    }

    if (state == ShapeState::Attack)
    {
        float gain = interpolate (attackCurve, phase);
        phase += attackPhaseInc;
        if (phase >= 1.0f) { state = ShapeState::Sustain; phase = 0.0f; }
        return gain;
    }

    if (state == ShapeState::Sustain)
    {
        float gain = interpolate (sustainCurve, phase);
        phase += sustainPhaseInc;
        if (phase >= 1.0f) { state = ShapeState::Idle; phase = 0.0f; }
        return gain;
    }

    return 1.0f; // Idle: unity gain
}
