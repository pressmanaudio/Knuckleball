#pragma once

class TransientDetector
{
public:
    void prepare (double sampleRate) noexcept;
    float process (float inputSample) noexcept; // returns detection 0..1

private:
    float updateEnv (float env, float in, float atk, float rel) noexcept;

    float fastEnv = 0.0f, slowEnv = 0.0f;
    float fastAtk = 0.0f, fastRel = 0.0f;
    float slowAtk = 0.0f, slowRel = 0.0f;
};
