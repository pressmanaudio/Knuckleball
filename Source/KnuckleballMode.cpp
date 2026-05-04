#include "KnuckleballMode.h"
#include <algorithm>

// Base knuckleball curve — unpredictable swoops across one bar
const std::vector<CurvePoint> KnuckleballMode::baseCurve
{
    { 0.0f,  1.0f  },
    { 0.1f,  0.05f },  // hard early dip
    { 0.2f,  2.0f  },  // big bounce
    { 0.3f,  0.2f  },  // deep mid dip
    { 0.42f, 2.2f  },  // strong peak
    { 0.5f,  0.1f  },  // deep valley
    { 0.6f,  1.8f  },  // climb
    { 0.72f, 0.05f },  // nearly silent
    { 0.82f, 2.0f  },  // late surge
    { 0.92f, 0.3f  },  // settle
    { 1.0f,  1.0f  },  // return to unity
};

void KnuckleballMode::prepare (double /*sampleRate*/) noexcept
{
    activeCurve  = baseCurve;
    lastBarPhase = 0.0;
}

void KnuckleballMode::onNewBar (float chaos) noexcept
{
    // Blend between base curve and a fully random curve based on chaos amount
    // chaos=0: identical to base every bar
    // chaos=1: completely random new curve every bar
    for (size_t i = 0; i < activeCurve.size(); ++i)
    {
        activeCurve[i].x = baseCurve[i].x; // x positions always stay fixed

        if (i == 0 || i == activeCurve.size() - 1)
        {
            activeCurve[i].y = 1.0f; // keep start/end at unity for clean loops
        }
        else
        {
            float randomY = random.nextFloat() * 2.0f + 0.05f; // 0.05 to 2.05
            activeCurve[i].y = baseCurve[i].y + chaos * (randomY - baseCurve[i].y);
        }
    }
}

float KnuckleballMode::interpolate (const std::vector<CurvePoint>& curve, float t) const noexcept
{
    if (curve.empty())         return 1.0f;
    if (t <= curve.front().x)  return curve.front().y;
    if (t >= curve.back().x)   return curve.back().y;

    for (size_t i = 1; i < curve.size(); ++i)
    {
        if (t <= curve[i].x)
        {
            float span  = curve[i].x - curve[i - 1].x;
            float alpha = span > 0.0f ? (t - curve[i - 1].x) / span : 0.0f;
            return curve[i - 1].y + alpha * (curve[i].y - curve[i - 1].y);
        }
    }
    return 1.0f;
}

float KnuckleballMode::process (double barPhase, float chaos) noexcept
{
    if (barPhase < lastBarPhase)
        onNewBar (chaos);
    lastBarPhase = barPhase;

    return interpolate (activeCurve, float (barPhase));
}
