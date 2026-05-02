#include "PluginEditor.h"

KnuckleballAudioProcessorEditor::KnuckleballAudioProcessorEditor (KnuckleballAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (700, 500);
}

KnuckleballAudioProcessorEditor::~KnuckleballAudioProcessorEditor() {}

void KnuckleballAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0x1a, 0x2e, 0x1a)); // field green placeholder
    g.setColour (juce::Colours::white);
    g.setFont (20.0f);
    g.drawFittedText ("KNUCKLEBALL", getLocalBounds(), juce::Justification::centred, 1);
}

void KnuckleballAudioProcessorEditor::resized() {}
