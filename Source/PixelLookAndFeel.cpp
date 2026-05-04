#include "PixelLookAndFeel.h"

// ── Palette ──────────────────────────────────────────────────────────────────
const juce::Colour PixelLookAndFeel::BG_DARK         (0x0d, 0x1a, 0x07);
const juce::Colour PixelLookAndFeel::BTN_OFF_BG      (0x1c, 0x28, 0x14);
const juce::Colour PixelLookAndFeel::BTN_HOVER_BG    (0x28, 0x3a, 0x1e);
const juce::Colour PixelLookAndFeel::BTN_ON_BG       (0xf8, 0xd0, 0x18);
const juce::Colour PixelLookAndFeel::ACCENT_YELLOW   (0xf8, 0xd0, 0x18);
const juce::Colour PixelLookAndFeel::ACCENT_RED      (0xcc, 0x18, 0x00);
const juce::Colour PixelLookAndFeel::TEXT_CREAM      (0xf8, 0xf0, 0xc8);
const juce::Colour PixelLookAndFeel::TEXT_DARK       (0x14, 0x10, 0x04);
const juce::Colour PixelLookAndFeel::BORDER_ACTIVE   (0x58, 0xd0, 0x48);
const juce::Colour PixelLookAndFeel::BORDER_INACTIVE (0x2c, 0x44, 0x1c);

// ── Font ─────────────────────────────────────────────────────────────────────
juce::Font PixelLookAndFeel::pixelFont (float size, bool bold)
{
    juce::FontOptions opts;
    opts = opts.withName (juce::Font::getDefaultMonospacedFontName())
               .withHeight (size)
               .withStyle (bold ? "Bold" : "Regular");
    return juce::Font (opts);
}

// ── Button background ─────────────────────────────────────────────────────────
void PixelLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                              juce::Button& btn,
                                              const juce::Colour&,
                                              bool isMouseOver,
                                              bool isDown)
{
    auto bounds = btn.getLocalBounds();
    bool toggled = btn.getToggleState();
    bool isKnuckleball = (btn.getComponentID() == "knuckleball");

    // ── Knuckleball Mode button: special treatment ───────────────────────────
    if (isKnuckleball)
    {
        juce::Colour fill = toggled ? ACCENT_YELLOW : ACCENT_RED;
        if (isMouseOver && !toggled) fill = ACCENT_RED.brighter (0.25f);
        if (isDown) fill = fill.darker (0.2f);

        // Outer black shadow border (1px offset)
        g.setColour (juce::Colours::black);
        g.fillRect (bounds.translated (2, 2));

        // Main fill
        g.setColour (fill);
        g.fillRect (bounds);

        // 2px bright inner border
        juce::Colour borderCol = toggled ? TEXT_CREAM : juce::Colour (0xff, 0x80, 0x60);
        g.setColour (borderCol);
        g.drawRect (bounds, 2);

        // Top-left highlight
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawLine (bounds.getX() + 2.f, bounds.getY() + 2.f,
                    bounds.getRight() - 2.f, bounds.getY() + 2.f, 1.f);
        g.drawLine (bounds.getX() + 2.f, bounds.getY() + 2.f,
                    bounds.getX() + 2.f, bounds.getBottom() - 2.f, 1.f);
        return;
    }

    // ── Standard pixel button ────────────────────────────────────────────────
    juce::Colour fill = BTN_OFF_BG;
    if (toggled)         fill = BTN_ON_BG;
    else if (isDown)     fill = BTN_HOVER_BG.brighter (0.3f);
    else if (isMouseOver) fill = BTN_HOVER_BG;

    // Outer 1px black frame
    g.setColour (juce::Colours::black);
    g.drawRect (bounds, 1);

    // Fill inside frame
    g.setColour (fill);
    g.fillRect (bounds.reduced (1));

    // Inner border: dim or lime depending on state
    juce::Colour border = toggled ? ACCENT_YELLOW : BORDER_INACTIVE;
    if (isMouseOver && !toggled) border = BORDER_ACTIVE;
    g.setColour (border);
    g.drawRect (bounds.reduced (1), 1);

    // Active: top/left highlight for 3-D pixel look
    if (toggled)
    {
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawLine (bounds.getX() + 2.f, bounds.getY() + 2.f,
                    bounds.getRight() - 2.f, bounds.getY() + 2.f, 1.f);
        g.drawLine (bounds.getX() + 2.f, bounds.getY() + 2.f,
                    bounds.getX() + 2.f, bounds.getBottom() - 2.f, 1.f);
        // Bottom/right shadow
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.drawLine (bounds.getX() + 2.f, bounds.getBottom() - 2.f,
                    bounds.getRight() - 2.f, bounds.getBottom() - 2.f, 1.f);
        g.drawLine (bounds.getRight() - 2.f, bounds.getY() + 2.f,
                    bounds.getRight() - 2.f, bounds.getBottom() - 2.f, 1.f);
    }
}

// ── Button text ───────────────────────────────────────────────────────────────
void PixelLookAndFeel::drawButtonText (juce::Graphics& g,
                                        juce::TextButton& btn,
                                        bool /*isMouseOver*/,
                                        bool /*isDown*/)
{
    bool toggled       = btn.getToggleState();
    bool isKnuckleball = (btn.getComponentID() == "knuckleball");
    auto bounds        = btn.getLocalBounds();

    float fontSize = juce::jmin (13.f, bounds.getHeight() * 0.42f);
    g.setFont (pixelFont (fontSize));

    juce::Colour textCol   = toggled ? TEXT_DARK   : TEXT_CREAM;
    juce::Colour shadowCol = toggled ? juce::Colour (0xf8, 0xa0, 0x00).withAlpha (0.6f)
                                     : juce::Colours::black.withAlpha (0.7f);

    if (isKnuckleball && !toggled)
        textCol = TEXT_CREAM; // always cream on red bg

    // 1-pixel drop shadow
    g.setColour (shadowCol);
    g.drawFittedText (btn.getButtonText(), bounds.translated (1, 1),
                      juce::Justification::centred, 1);

    g.setColour (textCol);
    g.drawFittedText (btn.getButtonText(), bounds,
                      juce::Justification::centred, 1);
}

// ── Rotary knob ───────────────────────────────────────────────────────────────
void PixelLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos,
                                          float startAngle, float endAngle,
                                          juce::Slider&)
{
    float cx = x + width  * 0.5f;
    float cy = y + height * 0.5f;
    float r  = juce::jmin (width, height) * 0.40f;

    // Outer shadow ring
    g.setColour (juce::Colours::black);
    g.fillEllipse (cx - r - 4.f, cy - r - 4.f, (r + 4.f) * 2.f, (r + 4.f) * 2.f);

    // Tick marks: 9 pixel-style rectangles around the arc
    for (int i = 0; i <= 8; ++i)
    {
        float angle = startAngle + (endAngle - startAngle) * i / 8.f;
        float tx = cx + (r + 3.f) * std::sin (angle);
        float ty = cy - (r + 3.f) * std::cos (angle);
        // Active ticks up to current value light up yellow
        bool lit = (float (i) / 8.f) <= sliderPos;
        g.setColour (lit ? ACCENT_YELLOW.withAlpha (0.7f) : BORDER_INACTIVE);
        g.fillRect ((int)(tx - 1.f), (int)(ty - 1.f), 2, 3);
    }

    // Track arc (dark background arc)
    {
        juce::Path track;
        track.addCentredArc (cx, cy, r, r, 0.f, startAngle, endAngle, true);
        g.setColour (BG_DARK);
        g.strokePath (track, juce::PathStrokeType (5.f));
    }

    // Value arc (NES yellow, square caps for pixel look)
    float valueAngle = startAngle + (endAngle - startAngle) * sliderPos;
    {
        juce::Path arc;
        arc.addCentredArc (cx, cy, r, r, 0.f, startAngle, valueAngle, true);
        g.setColour (ACCENT_YELLOW);
        g.strokePath (arc, juce::PathStrokeType (4.f,
                                                  juce::PathStrokeType::mitered,
                                                  juce::PathStrokeType::square));
    }

    // Knob body
    float kr = r * 0.76f;
    g.setColour (BTN_OFF_BG);
    g.fillEllipse (cx - kr, cy - kr, kr * 2.f, kr * 2.f);

    // Knob body border
    g.setColour (BORDER_INACTIVE);
    g.drawEllipse (cx - kr, cy - kr, kr * 2.f, kr * 2.f, 2.f);

    // Dot-matrix texture on knob face (3×3 grid)
    g.setColour (BORDER_INACTIVE.withAlpha (0.35f));
    for (int di = -1; di <= 1; ++di)
        for (int dj = -1; dj <= 1; ++dj)
            g.fillRect ((int)(cx + di * kr * 0.38f), (int)(cy + dj * kr * 0.38f), 1, 1);

    // Pointer line (cream, 2.5px)
    float px = cx + (kr * 0.65f) * std::sin (valueAngle);
    float py = cy - (kr * 0.65f) * std::cos (valueAngle);
    g.setColour (TEXT_CREAM);
    g.drawLine (cx, cy, px, py, 2.5f);

    // Center dot
    g.setColour (ACCENT_YELLOW);
    g.fillRect ((int)(cx - 2.f), (int)(cy - 2.f), 4, 4);
}

// ── Label ─────────────────────────────────────────────────────────────────────
void PixelLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.fillAll (juce::Colours::transparentBlack);

    if (!label.isBeingEdited())
    {
        g.setFont (pixelFont (11.f));

        // 1px drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawFittedText (label.getText(),
                          label.getLocalBounds().translated (1, 1),
                          label.getJustificationType(), 2);

        g.setColour (TEXT_CREAM);
        g.drawFittedText (label.getText(),
                          label.getLocalBounds(),
                          label.getJustificationType(), 2);
    }
}
