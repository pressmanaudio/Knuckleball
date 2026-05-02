#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class KnuckleballAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    KnuckleballAudioProcessorEditor (KnuckleballAudioProcessor&);
    ~KnuckleballAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    KnuckleballAudioProcessor& processorRef;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnuckleballAudioProcessorEditor)
};
