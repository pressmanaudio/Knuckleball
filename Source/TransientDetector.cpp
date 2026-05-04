#include "TransientDetector.h"
#include <cmath>
#include <algorithm>

static float makeCoeff (float ms, double sr)
{
    return std::exp (-1.0f / float (ms * 0.001 * sr));
}

void TransientDetector::prepare (double sampleRate) noexcept
{
    fastAtk = makeCoeff (0.1f,   sampleRate);
    fastRel = makeCoeff (8.0f,   sampleRate);
    slowAtk = makeCoeff (15.0f,  sampleRate);
    slowRel = makeCoeff (120.0f, sampleRate);
    fastEnv = slowEnv = 0.0f;
}

float TransientDetector::updateEnv (float env, float in, float atk, float rel) noexcept
{
    float coeff = (in > env) ? atk : rel;
    return coeff * env + (1.0f - coeff) * in;
}

float TransientDetector::process (float inputSample) noexcept
{
    float rect = std::abs (inputSample);
    fastEnv = updateEnv (fastEnv, rect, fastAtk, fastRel);
    slowEnv = updateEnv (slowEnv, rect, slowAtk, slowRel);
    return std::clamp ((fastEnv - slowEnv) * 5.0f, 0.0f, 1.0f);
}
