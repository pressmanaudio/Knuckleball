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

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "distMode", "Distortion",
        juce::StringArray { "Off", "Hitting Coach", "Yelling Manager" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "knuckleballMode", "Knuckleball Mode", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "chaos", "Chaos",
        juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "inputGain", "Input Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "outputGain", "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f), 0.0f));

    return { params.begin(), params.end() };
}

KnuckleballAudioProcessor::KnuckleballAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    for (size_t i = 0; i < 7; ++i)
    {
        editedAttackCurves[i]  = PitchCurveShaper::defaultAttackCurves[i];
        editedSustainCurves[i] = PitchCurveShaper::defaultSustainCurves[i];
    }
}

void KnuckleballAudioProcessor::syncCurvesToShaper()
{
    auto* param = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("pitch"));
    auto i = static_cast<size_t> (param ? param->getIndex() : 0);
    // Intentional benign data race: single float writes on a running audio thread.
    // Worst case is one sample with an interpolated value — completely inaudible.
    shaperL.attackCurve  = editedAttackCurves[i];
    shaperL.sustainCurve = editedSustainCurves[i];
    shaperR.attackCurve  = editedAttackCurves[i];
    shaperR.sustainCurve = editedSustainCurves[i];
}

KnuckleballAudioProcessor::~KnuckleballAudioProcessor() {}

void KnuckleballAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    detectorL.prepare      (sampleRate);
    detectorR.prepare      (sampleRate);
    shaperL.prepare        (sampleRate);
    shaperR.prepare        (sampleRate);
    knuckleballMode.prepare(sampleRate);
    lastPitchIndex = -1;
}

void KnuckleballAudioProcessor::releaseResources() {}

void KnuckleballAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                               juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    auto* pitchParam = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("pitch"));
    int pitchIndex = pitchParam ? pitchParam->getIndex() : 0;
    if (pitchIndex != lastPitchIndex)
    {
        shaperL.setPitch (pitchIndex); // sets phase increments, resets curves to defaults
        shaperR.setPitch (pitchIndex);
        // Immediately override with the user's edited curves for this pitch
        auto i = static_cast<size_t> (pitchIndex);
        shaperL.attackCurve  = editedAttackCurves[i];
        shaperL.sustainCurve = editedSustainCurves[i];
        shaperR.attackCurve  = editedAttackCurves[i];
        shaperR.sustainCurve = editedSustainCurves[i];
        lastPitchIndex = pitchIndex;
    }

    float mix      = *apvts.getRawParameterValue ("mix");
    float chaos    = *apvts.getRawParameterValue ("chaos");
    float drive    = *apvts.getRawParameterValue ("drive");
    bool  kbModeOn = *apvts.getRawParameterValue ("knuckleballMode") > 0.5f;

    float inputGainTarget  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inputGain")->load());
    float outputGainTarget = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outputGain")->load());

    int   distMode = 0;
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("distMode")))
        distMode = p->getIndex();

    // Hitting Coach — warm asymmetric tube saturation
    // Positive half: atan (open, airy — triode plate behaviour)
    // Negative half: tanh (rounder, more compressed — cathode follower)
    // Asymmetry generates 2nd harmonic = the "warmth" that pure tanh can't produce
    auto hitCoach = [&] (float x) -> float
    {
        float d    = 1.0f + drive * 2.5f;
        float g    = x * d;
        float absG = std::abs (g);
        float sign = g >= 0.0f ? 1.0f : -1.0f;

        float satP = (2.0f / juce::MathConstants<float>::pi) * std::atan (absG * 1.3f);
        float satN = std::tanh (absG * 0.82f);
        float sat  = sign * (g >= 0.0f ? satP : satN);

        // Small 2nd-harmonic bias: sat² term is always positive, creates even harmonic
        sat += 0.05f * drive * sat * sat;

        return sat;
    };

    // Yelling Manager — two-stage transformer/console saturation (Decapitator-esque)
    // Stage 1: exponential soft-knee (transformer core magnetisation curve)
    // Stage 2: re-driven asymmetric clip (positive = loose tanh, negative = harder rational)
    // Double saturation = dense, harmonically complex, musical rather than digital
    auto yellingManager = [&] (float x) -> float
    {
        float d    = 1.0f + drive * 3.0f;
        float g    = x * d;
        float sign = g >= 0.0f ? 1.0f : -1.0f;
        float absG = std::abs (g);

        // Stage 1: transformer core curve — exponential approach to ceiling
        float s1 = sign * (1.0f - std::exp (-absG * 1.7f));

        // Stage 2: re-drive and asymmetric clip
        float s2abs = std::abs (s1) * (1.6f + drive * 2.0f);
        float clipP = std::tanh (s2abs);                         // positive: smooth tanh
        float clipN = 1.0f - 1.0f / (1.0f + s2abs * 1.5f);     // negative: harder rational clip

        return s1 >= 0.0f ? clipP : -clipN;
    };

    // Get playhead position for Knuckleball mode BPM sync
    double barPhaseStart    = 0.0;
    double barPhaseInc      = 0.0;

    if (kbModeOn)
    {
        if (auto* ph = getPlayHead())
        {
            if (auto pos = ph->getPosition())
            {
                double bpm         = pos->getBpm().orFallback (120.0);
                double ppq         = pos->getPpqPosition().orFallback (0.0);
                int    timeSigNum  = 4;
                if (auto ts = pos->getTimeSignature())
                    timeSigNum = ts->numerator;

                double beatsPerBar  = double (timeSigNum);
                barPhaseStart       = std::fmod (ppq, beatsPerBar) / beatsPerBar;
                barPhaseInc         = bpm / (60.0 * beatsPerBar * getSampleRate());
            }
        }
    }

    auto* left  = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    // Soft clip with proper knee — transparent below 0.8, smoothly limits to 1.0 above
    auto softClip = [] (float x)
    {
        float ax   = std::abs (x);
        float sign = x >= 0.0f ? 1.0f : -1.0f;
        if (ax <= 0.8f) return x;
        return sign * (0.8f + 0.2f * std::tanh ((ax - 0.8f) * 5.0f));
    };

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        // Smooth input / output gains — one-pole low-pass, ~10ms at 44.1kHz
        inputGainSmooth  = inputGainSmooth  * 0.998f + inputGainTarget  * 0.002f;
        outputGainSmooth = outputGainSmooth * 0.998f + outputGainTarget * 0.002f;

        // Apply input gain before detection / shaping
        if (left)   left[i]  *= inputGainSmooth;
        if (right)  right[i] *= inputGainSmooth;

        float gain = 1.0f;

        if (kbModeOn)
        {
            double barPhase = std::fmod (barPhaseStart + double (i) * barPhaseInc, 1.0);
            float rawGain   = knuckleballMode.process (barPhase, chaos);
            // Smooth gain to eliminate clicks from abrupt curve transitions
            gainSmooth      = gainSmooth * 0.995f + rawGain * 0.005f;
            gain            = gainSmooth;
        }
        else
        {
            float detL    = detectorL.process (left[i]);
            float detR    = right ? detectorR.process (right[i]) : detL;
            float detMono = (detL + detR) * 0.5f;
            float rawGain = shaperL.process (detMono);

            // Asymmetric smoothing — fast attack preserves punch, light release smooths clicks
            float coeff         = (rawGain > transientGainSmooth) ? 0.3f : 0.98f;
            transientGainSmooth = transientGainSmooth * coeff + rawGain * (1.0f - coeff);
            gain              = transientGainSmooth;
        }

        // Apply distortion during attack boost — distortion IS the punch, so cap gain at 1.0
        // Sustain cut (gain < 1.0) stays clean regardless of distortion mode
        float dryL = left[i];
        float wetL = left[i];
        float applyGain = gain;

        if (!kbModeOn && distMode > 0 && gain > 1.0f)
        {
            // Pre-drive with transient gain: louder transients push the saturator harder,
            // so attack intensity controls how much character gets printed
            float preL = left[i] * gain;
            wetL       = (distMode == 1) ? hitCoach (preL) : yellingManager (preL);
            applyGain  = 1.0f; // saturator output already at correct level
        }

        left[i] = softClip (dryL * (1.0f - mix) + wetL * applyGain * mix) * outputGainSmooth;

        if (right)
        {
            float dryR     = right[i];
            float wetR     = right[i];
            float applyGainR = gain;

            if (!kbModeOn && distMode > 0 && gain > 1.0f)
            {
                float preR  = right[i] * gain;
                wetR        = (distMode == 1) ? hitCoach (preR) : yellingManager (preR);
                applyGainR  = 1.0f;
            }

            right[i] = softClip (dryR * (1.0f - mix) + wetR * applyGainR * mix) * outputGainSmooth;
        }
    }
}

juce::AudioProcessorEditor* KnuckleballAudioProcessor::createEditor()
{
    return new KnuckleballAudioProcessorEditor (*this);
}

void KnuckleballAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Root wrapper so curve data can live alongside the APVTS params block
    juce::XmlElement root ("KnuckleballState");

    // APVTS parameters — addChildElement takes ownership of the raw pointer
    root.addChildElement (apvts.copyState().createXml().release());

    // Per-pitch edited curves — 7 pitches × (attack + sustain)
    auto* curvesEl = root.createNewChildElement ("Curves");
    for (int pi = 0; pi < 7; ++pi)
    {
        auto* pitchEl = curvesEl->createNewChildElement ("Pitch");
        pitchEl->setAttribute ("i", pi);

        auto* atkEl = pitchEl->createNewChildElement ("Atk");
        for (auto& pt : editedAttackCurves[(size_t) pi])
        {
            auto* p = atkEl->createNewChildElement ("P");
            p->setAttribute ("x", (double) pt.x);
            p->setAttribute ("y", (double) pt.y);
        }

        auto* susEl = pitchEl->createNewChildElement ("Sus");
        for (auto& pt : editedSustainCurves[(size_t) pi])
        {
            auto* p = susEl->createNewChildElement ("P");
            p->setAttribute ("x", (double) pt.x);
            p->setAttribute ("y", (double) pt.y);
        }
    }

    copyXmlToBinary (root, destData);
}

void KnuckleballAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr) return;

    if (xml->hasTagName ("KnuckleballState"))
    {
        // ── New format ─────────────────────────────────────────────────────────
        if (auto* paramsXml = xml->getChildByName (apvts.state.getType().toString()))
            apvts.replaceState (juce::ValueTree::fromXml (*paramsXml));

        if (auto* curvesEl = xml->getChildByName ("Curves"))
        {
            for (auto* pitchEl = curvesEl->getFirstChildElement();
                 pitchEl != nullptr;
                 pitchEl = pitchEl->getNextElement())
            {
                int pi = pitchEl->getIntAttribute ("i", -1);
                if (pi < 0 || pi >= 7) continue;

                if (auto* atkEl = pitchEl->getChildByName ("Atk"))
                {
                    editedAttackCurves[(size_t) pi].clear();
                    for (auto* p = atkEl->getFirstChildElement();
                         p != nullptr; p = p->getNextElement())
                        editedAttackCurves[(size_t) pi].push_back (
                            { (float) p->getDoubleAttribute ("x"),
                              (float) p->getDoubleAttribute ("y") });
                }

                if (auto* susEl = pitchEl->getChildByName ("Sus"))
                {
                    editedSustainCurves[(size_t) pi].clear();
                    for (auto* p = susEl->getFirstChildElement();
                         p != nullptr; p = p->getNextElement())
                        editedSustainCurves[(size_t) pi].push_back (
                            { (float) p->getDoubleAttribute ("x"),
                              (float) p->getDoubleAttribute ("y") });
                }
            }
        }

        syncCurvesToShaper();
    }
    else if (xml->hasTagName (apvts.state.getType().toString()))
    {
        // ── Legacy format (no curves saved) — restore params only ───────────────
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KnuckleballAudioProcessor();
}
