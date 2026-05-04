#pragma once

#include "JuceHeader.h"
#include "TransientDetector.h"
#include "PitchCurveShaper.h"
#include "KnuckleballMode.h"

class KnuckleballAudioProcessor : public juce::AudioProcessor
{
public:
    KnuckleballAudioProcessor();
    ~KnuckleballAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Pitch names for UI
    static const juce::StringArray pitchNames;

    // Per-pitch editable curves — persist across pitch switches, modified by curve editor
    std::array<std::vector<CurvePoint>, 7> editedAttackCurves;
    std::array<std::vector<CurvePoint>, 7> editedSustainCurves;

    // Push the current pitch's edited curves to shaperL/R — call from message thread after drag
    void syncCurvesToShaper();

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    TransientDetector detectorL, detectorR;
    PitchCurveShaper  shaperL, shaperR;
    KnuckleballMode   knuckleballMode;
    int   lastPitchIndex      = -1;
    float gainSmooth          = 1.0f; // Knuckleball mode gain smoothing
    float transientGainSmooth = 1.0f; // transient shaper gain smoothing
    float inputGainSmooth     = 1.0f; // smoothed linear input gain
    float outputGainSmooth    = 1.0f; // smoothed linear output gain

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnuckleballAudioProcessor)
};
