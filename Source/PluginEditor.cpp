#include "PluginEditor.h"
#include "PixelSprites.h"

KnuckleballAudioProcessorEditor::KnuckleballAudioProcessorEditor (KnuckleballAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p),
      inputAttachment  (p.apvts, "inputGain",      inputSlider),
      outputAttachment (p.apvts, "outputGain",     outputSlider),
      mixAttachment    (p.apvts, "mix",            mixSlider),
      driveAttachment  (p.apvts, "drive",          driveSlider),
      chaosAttachment  (p.apvts, "chaos",          chaosSlider),
      knuckleballModeAttachment (p.apvts, "knuckleballMode", knuckleballModeButton)
{
    setSize (700, 500);
    setLookAndFeel (&pixelLF);

    // Pitch buttons
    const juce::StringArray& names = KnuckleballAudioProcessor::pitchNames;
    for (int i = 0; i < 7; ++i)
    {
        pitchButtons[i].setButtonText (names[i].toUpperCase());
        pitchButtons[i].setClickingTogglesState (false);
        pitchButtons[i].onClick = [this, i]()
        {
            auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                processorRef.apvts.getParameter ("pitch"));
            if (param) param->setValueNotifyingHost (param->convertTo0to1 (i));
            updatePitchButtons();
        };
        addAndMakeVisible (pitchButtons[i]);
    }

    // Knobs
    for (auto* s : { &inputSlider, &outputSlider, &mixSlider, &driveSlider, &chaosSlider })
    {
        s->setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
        addAndMakeVisible (s);
    }

    // dB sliders: show one decimal place so "0.0 dB" reads cleanly
    for (auto* s : { &inputSlider, &outputSlider })
    {
        s->setNumDecimalPlacesToDisplay (1);
        s->setTextValueSuffix (" dB");
    }

    inputLabel.setText  ("INPUT",  juce::dontSendNotification);
    outputLabel.setText ("OUTPUT", juce::dontSendNotification);
    mixLabel.setText    ("MIX",    juce::dontSendNotification);
    driveLabel.setText  ("DRIVE",  juce::dontSendNotification);
    chaosLabel.setText  ("CHAOS",  juce::dontSendNotification);

    for (auto* l : { &inputLabel, &outputLabel, &mixLabel, &driveLabel, &chaosLabel })
    {
        l->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    }

    // Distortion buttons — radio style
    hitCoachButton.setButtonText ("HITTING COACH");
    hitCoachButton.setClickingTogglesState (false);
    hitCoachButton.onClick = [this]()
    {
        auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processorRef.apvts.getParameter ("distMode"));
        if (param)
        {
            int next = (param->getIndex() == 1) ? 0 : 1;
            param->setValueNotifyingHost (param->convertTo0to1 (next));
        }
        updateDistButtons();
    };
    addAndMakeVisible (hitCoachButton);

    yellingManagerButton.setButtonText ("YELLING MANAGER");
    yellingManagerButton.setClickingTogglesState (false);
    yellingManagerButton.onClick = [this]()
    {
        auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processorRef.apvts.getParameter ("distMode"));
        if (param)
        {
            int next = (param->getIndex() == 2) ? 0 : 2;
            param->setValueNotifyingHost (param->convertTo0to1 (next));
        }
        updateDistButtons();
    };
    addAndMakeVisible (yellingManagerButton);

    knuckleballModeButton.setButtonText ("KNUCKLEBALL MODE");
    knuckleballModeButton.setClickingTogglesState (true);
    knuckleballModeButton.setComponentID ("knuckleball"); // triggers special LF treatment
    addAndMakeVisible (knuckleballModeButton);

    processorRef.apvts.addParameterListener ("pitch",    this);
    processorRef.apvts.addParameterListener ("distMode", this);
    updatePitchButtons();
    updateDistButtons();

    startTimerHz (60);
}

KnuckleballAudioProcessorEditor::~KnuckleballAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
    processorRef.apvts.removeParameterListener ("pitch",    this);
    processorRef.apvts.removeParameterListener ("distMode", this);
}

void KnuckleballAudioProcessorEditor::parameterChanged (const juce::String& paramID, float)
{
    if (paramID == "pitch")
        juce::MessageManager::callAsync ([this] { animPhase = 0.f; updatePitchButtons(); repaint(); });
    if (paramID == "distMode")
        juce::MessageManager::callAsync ([this] { updateDistButtons(); });
}

void KnuckleballAudioProcessorEditor::timerCallback()
{
    // Per-pitch speeds proportional to real mph: Fastball 95, Sinker 90, Cutter 88,
    // Splitter 85, Slider 84, Changeup 83, Curveball 78
    static const float speeds[7] = {
        0.043f, // Fastball
        0.022f, // Curveball
        0.027f, // Slider
        0.020f, // Changeup  — deliberately slow, that's the whole point
        0.037f, // Sinker
        0.034f, // Cutter
        0.029f, // Splitter
    };

    auto* param = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("pitch"));
    int idx = param ? param->getIndex() : 0;

    animPhase += speeds[idx];
    if (animPhase > 1.0f) animPhase = 0.f;

    // Only dirty the sprite strip — leave curve display and knobs untouched
    repaint (0, 58, getWidth(), 57);
}

void KnuckleballAudioProcessorEditor::updatePitchButtons()
{
    auto* param = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("pitch"));
    int current = param ? param->getIndex() : 0;
    for (int i = 0; i < 7; ++i)
        pitchButtons[i].setToggleState (i == current, juce::dontSendNotification);
}

void KnuckleballAudioProcessorEditor::updateDistButtons()
{
    auto* param = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("distMode"));
    int current = param ? param->getIndex() : 0;
    hitCoachButton.setToggleState     (current == 1, juce::dontSendNotification);
    yellingManagerButton.setToggleState (current == 2, juce::dontSendNotification);
}

// ── Paint ─────────────────────────────────────────────────────────────────────
void KnuckleballAudioProcessorEditor::paint (juce::Graphics& g)
{
    using PLF = PixelLookAndFeel;

    // Resolve pitch index once — used by both sprite strip and curve display
    auto* pitchParam = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("pitch"));
    auto pi = static_cast<size_t> (pitchParam ? pitchParam->getIndex() : 0);

    // ── Background ────────────────────────────────────────────────────────────
    g.fillAll (PLF::BG_DARK);

    // Dot-matrix texture: 1px green dots every 4px (NES background feel)
    g.setColour (juce::Colour (0x1e, 0x38, 0x12));
    for (int gy = 0; gy < getHeight(); gy += 4)
        for (int gx = 0; gx < getWidth(); gx += 4)
            g.fillRect (gx, gy, 1, 1);

    // Header band behind pitch buttons
    g.setColour (juce::Colour (0x08, 0x10, 0x04));
    g.fillRect (0, 0, getWidth(), 58);

    // Thin separator line under header
    g.setColour (PLF::BORDER_INACTIVE);
    g.drawHorizontalLine (58, 0.f, (float) getWidth());

    // ── Sprite header strip (y=58 to y=115) ──────────────────────────────────
    // Current pitch name in the sprite strip — updates when pitch changes
    juce::String pitchName = KnuckleballAudioProcessor::pitchNames[(int) pi].toUpperCase();
    g.setFont (PLF::pixelFont (14.f));
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawText (pitchName, 1, 62, 700, 16, juce::Justification::centred);
    g.setColour (PLF::ACCENT_YELLOW);
    g.drawText (pitchName, 0, 61, 700, 16, juce::Justification::centred);

    // Pitcher sprite (left) — centred in the 54x54 box at (4, 59)
    // sprite: 16 cols x 20 rows x scale 2 = 32 x 40 px → offset (11, 7) inside box
    PixelSprites::drawPitcher (g, 15, 66);

    // Glove sprite (right) — centred in the 54x54 box at (642, 59)
    // sprite: 14 cols x 13 rows x scale 2 = 28 x 26 px → offset (13, 14) inside box
    PixelSprites::drawGlove (g, 655, 73);

    // ── Ball trajectory — pitch-specific bezier shapes ───────────────────────
    // Each row: {sx, sy, cp1x, cp1y, cp2x, cp2y, ex, ey} — all absolute pixels
    // Strip runs y=58..115 (57px), center ~y=86. Positive y = downward break.
    static const float traj[7][8] = {
        //  sx     sy    cp1x   cp1y   cp2x   cp2y    ex     ey
        {  58.f, 84.f, 292.f, 79.f, 467.f, 86.f, 642.f, 87.f }, // Fastball  — nearly flat
        {  58.f, 84.f, 258.f, 76.f, 450.f, 110.f, 642.f, 110.f }, // Curveball — big 12-to-6 drop
        {  58.f, 84.f, 292.f, 81.f, 480.f, 103.f, 642.f, 101.f }, // Slider    — steady sweep down
        {  58.f, 84.f, 280.f, 82.f, 458.f, 92.f, 642.f, 94.f }, // Changeup  — gentle fade
        {  58.f, 84.f, 220.f, 93.f, 420.f, 105.f, 642.f, 107.f }, // Sinker    — early sinking action
        {  58.f, 84.f, 292.f, 84.f, 490.f, 74.f, 642.f, 72.f }, // Cutter    — rides up, late cut
        {  58.f, 84.f, 310.f, 83.f, 530.f, 110.f, 642.f, 110.f }, // Splitter  — flat then falls off table
    };

    auto& tr = traj[pi];
    float sx   = tr[0], sy   = tr[1];
    float cp1x = tr[2], cp1y = tr[3];
    float cp2x = tr[4], cp2y = tr[5];
    float ex   = tr[6], ey   = tr[7];

    // Helper: evaluate cubic bezier at parameter u
    auto bezier = [&] (float u) -> juce::Point<float>
    {
        float mt = 1.f - u;
        return { mt*mt*mt*sx  + 3*mt*mt*u*cp1x + 3*mt*u*u*cp2x + u*u*u*ex,
                 mt*mt*mt*sy  + 3*mt*mt*u*cp1y + 3*mt*u*u*cp2y + u*u*u*ey };
    };

    // Draw full trajectory as a dim ghost line so you can read the shape
    {
        juce::Path ghost;
        ghost.startNewSubPath (sx, sy);
        ghost.cubicTo (cp1x, cp1y, cp2x, cp2y, ex, ey);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.strokePath (ghost, juce::PathStrokeType (1.5f,
                                                    juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    // Animated comet: 5-dot trail + bright head
    static const int trailLen = 5;
    static const float trailStep = 0.055f;

    for (int i = trailLen; i >= 0; --i)
    {
        float u = animPhase - i * trailStep;
        if (u < 0.f || u > 1.f) continue;

        auto pt = bezier (u);

        bool isHead = (i == 0);
        float alpha   = isHead ? 0.95f : 0.55f - i * 0.08f;
        float dotSize = isHead ? 6.0f  : 4.5f - i * 0.5f;

        if (isHead)
        {
            // Glow ring around the head
            g.setColour (juce::Colours::white.withAlpha (0.25f));
            g.fillEllipse (pt.x - 5.f, pt.y - 5.f, 10.f, 10.f);
        }

        g.setColour (juce::Colours::white.withAlpha (alpha));
        g.fillEllipse (pt.x - dotSize * 0.5f, pt.y - dotSize * 0.5f, dotSize, dotSize);
    }

    // ── Curve display area ────────────────────────────────────────────────────
    auto& atkCurve = processorRef.editedAttackCurves[pi];
    auto& susCurve = processorRef.editedSustainCurves[pi];

    juce::Rectangle<float> fullArea (10.f, 115.f, 465.f, 275.f);
    juce::Rectangle<float> atkArea  (10.f, 115.f, 232.f, 275.f);
    juce::Rectangle<float> susArea  (242.f, 115.f, 233.f, 275.f);

    // Scoreboard-style border: 2px black outer + 1px lime inner
    g.setColour (juce::Colours::black);
    g.drawRect (fullArea.expanded (2.f), 2.f);
    g.setColour (PLF::BORDER_INACTIVE);
    g.drawRect (fullArea.expanded (1.f), 1.f);

    // Fill
    g.setColour (juce::Colour (0x08, 0x12, 0x05));
    g.fillRect (fullArea);

    // Inner dot-matrix texture (denser, gives CRT screen feel)
    g.setColour (juce::Colour (0x12, 0x24, 0x0a));
    for (int gy = (int) fullArea.getY(); gy < (int) fullArea.getBottom(); gy += 4)
        for (int gx = (int) fullArea.getX(); gx < (int) fullArea.getRight(); gx += 4)
            g.fillRect (gx, gy, 1, 1);

    // Horizontal grid lines
    g.setColour (juce::Colour (0x1c, 0x34, 0x10));
    for (int row = 1; row < 4; ++row)
    {
        float gy = fullArea.getY() + fullArea.getHeight() * row / 4.f;
        g.drawHorizontalLine ((int) gy, fullArea.getX(), fullArea.getRight());
    }

    // Unity gain: dashed lime line (4px on, 4px off)
    float unityY = fullArea.getBottom() - (1.0f / 3.0f) * fullArea.getHeight();
    g.setColour (PLF::BORDER_INACTIVE.withAlpha (0.8f));
    for (float dx = fullArea.getX(); dx < fullArea.getRight(); dx += 8.f)
        g.drawHorizontalLine ((int) unityY, dx, dx + 4.f);

    // Attack / Sustain divider
    g.setColour (juce::Colour (0x30, 0x50, 0x20));
    g.drawVerticalLine (242, fullArea.getY(), fullArea.getBottom());

    // Section labels
    g.setFont (PLF::pixelFont (9.f));
    g.setColour (PLF::BORDER_INACTIVE);
    g.drawText ("ATTACK",  atkArea.withHeight (15.f), juce::Justification::centred);
    g.drawText ("SUSTAIN", susArea.withHeight (15.f), juce::Justification::centred);

    // ── Curve drawing ─────────────────────────────────────────────────────────
    // hoverIdx / activeIdx: index of hovered or dragged control point (-1 = none)
    auto drawPixelCurve = [&] (const std::vector<CurvePoint>& curve,
                                juce::Rectangle<float> area,
                                juce::Colour lineColour,
                                juce::Colour dotColour,
                                int hoverIdx, int activeIdx)
    {
        static constexpr float maxGain = 3.0f;
        juce::Path path;
        bool first = true;

        for (int step = 0; step <= 120; ++step)
        {
            float t       = float (step) / 120.f;
            float px      = area.getX() + t * area.getWidth();
            float gainVal = 1.0f;

            if (t <= curve.front().x) gainVal = curve.front().y;
            else if (t >= curve.back().x) gainVal = curve.back().y;
            else
            {
                for (size_t k = 1; k < curve.size(); ++k)
                {
                    if (t <= curve[k].x)
                    {
                        float span  = curve[k].x - curve[k - 1].x;
                        float alpha = span > 0.f ? (t - curve[k - 1].x) / span : 0.f;
                        gainVal = curve[k - 1].y + alpha * (curve[k].y - curve[k - 1].y);
                        break;
                    }
                }
            }

            float py = area.getBottom() - (gainVal / maxGain) * area.getHeight();
            py = std::clamp (py, area.getY(), area.getBottom());

            if (first) { path.startNewSubPath (px, py); first = false; }
            else        path.lineTo (px, py);
        }

        g.setColour (lineColour);
        g.strokePath (path, juce::PathStrokeType (2.5f,
                                                   juce::PathStrokeType::mitered,
                                                   juce::PathStrokeType::square));

        // Control points — size and colour reflect interaction state
        for (int ci = 0; ci < (int) curve.size(); ++ci)
        {
            float cpx = area.getX() + curve[(size_t) ci].x * area.getWidth();
            float cpy = area.getBottom() - (curve[(size_t) ci].y / maxGain) * area.getHeight();
            cpy = std::clamp (cpy, area.getY(), area.getBottom());

            bool isDragging = (ci == activeIdx);
            bool isHovering = (ci == hoverIdx && activeIdx < 0);

            int sz = isDragging ? 12 : (isHovering ? 10 : 8);
            juce::Colour fill = isDragging ? PLF::ACCENT_YELLOW
                              : isHovering ? PLF::BORDER_ACTIVE
                              : dotColour;

            g.setColour (juce::Colours::black);
            g.fillRect ((int) cpx - sz / 2, (int) cpy - sz / 2 + 2, sz, sz);
            g.setColour (fill);
            g.fillRect ((int) cpx - sz / 2, (int) cpy - sz / 2, sz, sz);
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillRect ((int) cpx - sz / 2, (int) cpy - sz / 2, 2, 2);
        }
    };

    int hoverAtk = (hoverPtIdx >= 0 &&  hoverIsAtk) ? hoverPtIdx : -1;
    int hoverSus = (hoverPtIdx >= 0 && !hoverIsAtk) ? hoverPtIdx : -1;
    int dragAtk  = (dragPtIdx  >= 0 &&  dragIsAtk)  ? dragPtIdx  : -1;
    int dragSus  = (dragPtIdx  >= 0 && !dragIsAtk)  ? dragPtIdx  : -1;

    drawPixelCurve (atkCurve, atkArea,
                    juce::Colour (0x44, 0xff, 0x88), PLF::ACCENT_YELLOW,
                    hoverAtk, dragAtk);
    drawPixelCurve (susCurve, susArea,
                    juce::Colour (0x44, 0xaa, 0xff), PLF::TEXT_CREAM,
                    hoverSus, dragSus);

    // CRT scanlines over curve display (every other row, 18% dark overlay)
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (float sy = fullArea.getY() + 1.f; sy < fullArea.getBottom(); sy += 2.f)
        g.fillRect (fullArea.getX(), sy, fullArea.getWidth(), 1.f);

    // Final border overlay (on top of scanlines)
    g.setColour (PLF::BORDER_INACTIVE.withAlpha (0.9f));
    g.drawRect (fullArea, 1.f);

    // ── Right panel labels ─────────────────────────────────────────────────────
    g.setFont (PLF::pixelFont (9.f));
    g.setColour (PLF::BORDER_ACTIVE.withAlpha (0.85f));
    g.drawText ("DISTORTION", 485, 308, 210, 12, juce::Justification::centred);

    // Panel outline
    g.setColour (PLF::BORDER_INACTIVE.withAlpha (0.4f));
    g.drawRect (juce::Rectangle<int> (483, 112, 215, 276), 1);
}

// ── Curve editor helpers ──────────────────────────────────────────────────────
// Shared geometry — keep in sync with paint()
static juce::Rectangle<float> kAtkArea() { return { 10.f, 115.f, 232.f, 275.f }; }
static juce::Rectangle<float> kSusArea() { return { 242.f, 115.f, 233.f, 275.f }; }
static constexpr float kMaxGain   = 3.0f;
static constexpr float kHitRadius = 10.f;

int KnuckleballAudioProcessorEditor::hitTest (const std::vector<CurvePoint>& curve,
                                               juce::Rectangle<float> area,
                                               juce::Point<float> pos,
                                               float hitRadius)
{
    for (int i = 0; i < (int) curve.size(); ++i)
    {
        float px = area.getX() + curve[(size_t) i].x * area.getWidth();
        float py = area.getBottom() - (curve[(size_t) i].y / kMaxGain) * area.getHeight();
        float dx = pos.x - px,  dy = pos.y - py;
        if (dx * dx + dy * dy <= hitRadius * hitRadius)
            return i;
    }
    return -1;
}

void KnuckleballAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    auto* param = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("pitch"));
    auto pi = static_cast<size_t> (param ? param->getIndex() : 0);

    int idx = hitTest (processorRef.editedAttackCurves[pi], kAtkArea(), e.position, kHitRadius);
    if (idx >= 0) { dragPtIdx = idx; dragIsAtk = true;  return; }

    idx = hitTest (processorRef.editedSustainCurves[pi], kSusArea(), e.position, kHitRadius);
    if (idx >= 0) { dragPtIdx = idx; dragIsAtk = false; }
}

void KnuckleballAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (dragPtIdx < 0) return;

    auto* param = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("pitch"));
    auto pi = static_cast<size_t> (param ? param->getIndex() : 0);

    auto  area  = dragIsAtk ? kAtkArea() : kSusArea();
    auto& curve = dragIsAtk ? processorRef.editedAttackCurves[pi]
                            : processorRef.editedSustainCurves[pi];

    float newX = (e.position.x - area.getX()) / area.getWidth();
    float newY = (area.getBottom() - e.position.y) / area.getHeight() * kMaxGain;
    newY = std::clamp (newY, 0.0f, kMaxGain);

    // Endpoints: lock x. Interior: clamp between neighbours with a small margin.
    if (dragPtIdx == 0)
        newX = 0.0f;
    else if (dragPtIdx == (int) curve.size() - 1)
        newX = 1.0f;
    else
        newX = std::clamp (newX,
                           curve[(size_t) dragPtIdx - 1].x + 0.02f,
                           curve[(size_t) dragPtIdx + 1].x - 0.02f);

    curve[(size_t) dragPtIdx] = { newX, newY };
    processorRef.syncCurvesToShaper();

    repaint (8, 112, 470, 280); // curve display only
}

void KnuckleballAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    dragPtIdx = -1;
    setMouseCursor (juce::MouseCursor::NormalCursor);
}

void KnuckleballAudioProcessorEditor::mouseMove (const juce::MouseEvent& e)
{
    auto* param = dynamic_cast<juce::AudioParameterChoice*> (
        processorRef.apvts.getParameter ("pitch"));
    auto pi = static_cast<size_t> (param ? param->getIndex() : 0);

    int  prevIdx  = hoverPtIdx;
    bool prevIsAtk = hoverIsAtk;

    int idx = hitTest (processorRef.editedAttackCurves[pi], kAtkArea(), e.position, kHitRadius);
    if (idx >= 0) { hoverPtIdx = idx; hoverIsAtk = true; }
    else
    {
        idx = hitTest (processorRef.editedSustainCurves[pi], kSusArea(), e.position, kHitRadius);
        hoverPtIdx = idx;
        hoverIsAtk = false;
    }

    setMouseCursor (hoverPtIdx >= 0 ? juce::MouseCursor::UpDownLeftRightResizeCursor
                                    : juce::MouseCursor::NormalCursor);

    if (hoverPtIdx != prevIdx || hoverIsAtk != prevIsAtk)
        repaint (8, 112, 470, 280);
}

// ── Layout ────────────────────────────────────────────────────────────────────
void KnuckleballAudioProcessorEditor::resized()
{
    int btnW = 700 / 7;
    for (int i = 0; i < 7; ++i)
        pitchButtons[i].setBounds (i * btnW, 0, btnW, 58);

    // Right panel — 2×2 knob grid then distortion buttons
    // Col layout: col1=485 (left), col2=593 (right), each knob 100px wide
    constexpr int col1  = 485;
    constexpr int col2  = 593;
    constexpr int kW    = 100;   // knob width
    constexpr int kH    = 75;    // knob height (slightly compact vs old 90)
    constexpr int lH    = 18;    // label height

    // Row 1: Input | Output
    inputSlider.setBounds  (col1, 115,       kW, kH);
    outputSlider.setBounds (col2, 115,       kW, kH);
    inputLabel.setBounds   (col1, 115 + kH,  kW, lH);
    outputLabel.setBounds  (col2, 115 + kH,  kW, lH);

    // Row 2: Mix | Drive
    constexpr int row2Y = 115 + kH + lH + 7;   // 7px gap between rows
    mixSlider.setBounds    (col1, row2Y,       kW, kH);
    driveSlider.setBounds  (col2, row2Y,       kW, kH);
    mixLabel.setBounds     (col1, row2Y + kH,  kW, lH);
    driveLabel.setBounds   (col2, row2Y + kH,  kW, lH);

    // Distortion buttons below the knob grid
    constexpr int btnY = row2Y + kH + lH + 9;
    hitCoachButton.setBounds      (col1, btnY,      210, 28);
    yellingManagerButton.setBounds (col1, btnY + 32, 210, 28);

    knuckleballModeButton.setBounds (10,  415, 230, 48);
    chaosSlider.setBounds           (290, 402, 85,  74);
    chaosLabel.setBounds            (290, 476, 85,  18);
}
