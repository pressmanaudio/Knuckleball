#pragma once

#include "JuceHeader.h"
#include "PluginProcessor.h"
#include "PixelLookAndFeel.h"

class KnuckleballAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::AudioProcessorValueTreeState::Listener,
                                        private juce::Timer
{
public:
    KnuckleballAudioProcessorEditor (KnuckleballAudioProcessor&);
    ~KnuckleballAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void parameterChanged (const juce::String& paramID, float newValue) override;
    void timerCallback() override;
    void updatePitchButtons();

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    // Returns the index of the control point under mousePos in the given curve area,
    // or -1 if none is within the hit radius.
    static int hitTest (const std::vector<CurvePoint>& curve,
                        juce::Rectangle<float> area,
                        juce::Point<float> mousePos,
                        float hitRadius = 10.f);

    // Curve editor drag / hover state
    int  dragPtIdx  = -1;
    bool dragIsAtk  = true;
    int  hoverPtIdx = -1;
    bool hoverIsAtk = true;

    KnuckleballAudioProcessor& processorRef;

    // Pitch selector
    std::array<juce::TextButton, 7> pitchButtons;

    // Knobs
    juce::Slider inputSlider, outputSlider;
    juce::Label  inputLabel,  outputLabel;
    juce::Slider mixSlider, driveSlider, chaosSlider;
    juce::Label  mixLabel,  driveLabel,  chaosLabel;

    // Distortion buttons (radio style)
    juce::TextButton hitCoachButton;
    juce::TextButton yellingManagerButton;
    juce::TextButton knuckleballModeButton;

    void updateDistButtons();

    // Attachments
    juce::AudioProcessorValueTreeState::SliderAttachment inputAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment outputAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment mixAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment driveAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment chaosAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment knuckleballModeAttachment;

    PixelLookAndFeel pixelLF;
    float animPhase = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnuckleballAudioProcessorEditor)
};
