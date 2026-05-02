#include "PluginProcessor.h"
#include "PluginEditor.h"

const juce::StringArray KnuckleballAudioProcessor::pitchNames
{
    "Fastball", "Curveball", "Knuckleball", "Slider", "Sweeper", "2-Seam", "Changeup"
};

juce::AudioProcessorValueTreeState::ParameterLayout KnuckleballAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "pitch", "Pitch", pitchNames, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "drive", "Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "tapeSat", "Tape Saturation", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "knuckleballMode", "Knuckleball Mode", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "chaos", "Chaos",
        juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));

    return { params.begin(), params.end() };
}

KnuckleballAudioProcessor::KnuckleballAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

KnuckleballAudioProcessor::~KnuckleballAudioProcessor() {}

void KnuckleballAudioProcessor::prepareToPlay (double /*sampleRate*/, int /*samplesPerBlock*/) {}

void KnuckleballAudioProcessor::releaseResources() {}

void KnuckleballAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                               juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;
    // DSP goes here — Phase 2
    (void) buffer;
}

juce::AudioProcessorEditor* KnuckleballAudioProcessor::createEditor()
{
    return new KnuckleballAudioProcessorEditor (*this);
}

void KnuckleballAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KnuckleballAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KnuckleballAudioProcessor();
}
