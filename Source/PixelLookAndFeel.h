#pragma once

#include "JuceHeader.h"

// NES/arcade 8-bit look and feel — Bases Loaded / RBI Baseball aesthetic
class PixelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    // ── NES palette ─────────────────────────────────────────────────────────
    static const juce::Colour BG_DARK;         // near-black field
    static const juce::Colour BTN_OFF_BG;      // dark inactive button
    static const juce::Colour BTN_HOVER_BG;    // hover tint
    static const juce::Colour BTN_ON_BG;       // active: NES yellow
    static const juce::Colour ACCENT_YELLOW;   // NES yellow
    static const juce::Colour ACCENT_RED;      // NES red
    static const juce::Colour TEXT_CREAM;      // off-white text
    static const juce::Colour TEXT_DARK;       // dark text on yellow
    static const juce::Colour BORDER_ACTIVE;   // lime green border
    static const juce::Colour BORDER_INACTIVE; // dim green border

    // Monospaced bold font — simulates pixel-font look without an embedded file
    static juce::Font pixelFont (float size, bool bold = true);

    // ── LookAndFeel overrides ────────────────────────────────────────────────
    void drawButtonBackground (juce::Graphics&, juce::Button&,
                                const juce::Colour& backgroundColour,
                                bool isMouseOver, bool isDown) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool isMouseOver, bool isDown) override;

    void drawRotarySlider (juce::Graphics&,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLabel (juce::Graphics&, juce::Label&) override;
};
