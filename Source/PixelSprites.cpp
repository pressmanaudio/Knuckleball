#include "PixelSprites.h"

namespace PixelSprites
{

// ── Shared palette ────────────────────────────────────────────────────────────
// Index 0 is always transparent (skip draw).  All others are opaque NES colours.
static const juce::Colour kPal[] =
{
    juce::Colours::transparentBlack,        // 0  transparent
    juce::Colour (0x1a, 0x10, 0x08),        // 1  black / outline
    juce::Colour (0xd4, 0x88, 0x5c),        // 2  skin
    juce::Colour (0xf0, 0xe8, 0xd8),        // 3  cream / white jersey
    juce::Colour (0xcc, 0x18, 0x00),        // 4  NES red  (cap, stripe)
    juce::Colour (0x90, 0x90, 0xa0),        // 5  jersey shadow / side seam
    juce::Colour (0xdc, 0xd8, 0xc0),        // 6  light cream pants
    juce::Colour (0x18, 0x10, 0x08),        // 7  shoe black
    juce::Colour (0x7a, 0x3c, 0x12),        // 8  glove brown
    juce::Colour (0xb8, 0x70, 0x28),        // 9  glove tan highlight
};

static void drawSprite (juce::Graphics& g, int x, int y, int scale,
                        const uint8_t* pixels, int w, int h)
{
    for (int row = 0; row < h; ++row)
    {
        for (int col = 0; col < w; ++col)
        {
            uint8_t idx = pixels[(size_t) row * (size_t) w + (size_t) col];
            if (idx == 0) continue;
            g.setColour (kPal[idx]);
            g.fillRect (x + col * scale, y + row * scale, scale, scale);
        }
    }
}

// ── Pitcher sprite — 16 wide x 20 tall ───────────────────────────────────────
// Facing RIGHT.  Pitching arm (right arm) extends toward col 14.
// Glove hand (left arm) is tucked forward around rows 11-12.
// Legs stride: front foot toward col 8, back foot at col 3.
//
// Row layout:
//   0-1  : ball cap (red) with bill pointing right
//   2-4  : head (skin)
//   5    : neck / collar
//   6-9  : torso + pitching arm extension
//   10   : hips + throwing hand
//   11-13: hips + non-pitching glove mitt visible
//   14-19: striding legs and shoes
static const uint8_t kPitcher[20 * 16] =
{
    // row 0  -- cap crown
    0,0,1,4,4,4,4,1,0,0,0,0,0,0,0,0,
    // row 1  -- cap + bill to the right
    0,1,4,4,4,4,4,4,1,1,0,0,0,0,0,0,
    // row 2  -- head
    0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,
    // row 3  -- head
    0,1,2,2,2,2,2,2,1,0,0,0,0,0,0,0,
    // row 4  -- chin / jaw
    0,0,1,2,2,2,2,1,0,0,0,0,0,0,0,0,
    // row 5  -- neck / collar band
    0,0,1,3,3,3,3,1,0,0,0,0,0,0,0,0,
    // row 6  -- shoulders; right arm begins at col 10
    0,1,3,3,4,3,3,3,3,1,2,1,0,0,0,0,
    // row 7  -- torso + arm reaches col 11
    1,3,3,3,4,3,3,3,3,2,2,2,1,0,0,0,
    // row 8  -- torso + arm reaches col 12
    1,5,3,3,4,3,3,3,3,3,2,2,2,1,0,0,
    // row 9  -- torso + arm nearly fully extended to col 13
    1,5,3,3,3,3,3,3,3,3,3,2,2,2,1,0,
    // row 10 -- hips left; throwing hand cols 8-13
    0,1,6,6,6,6,6,1,2,2,2,2,3,3,1,0,
    // row 11 -- hips; glove mitt (brown) cols 10-12
    0,1,6,6,6,6,1,0,0,1,8,8,8,1,0,0,
    // row 12 -- thigh left; wrist + glove cols 9-11
    0,0,1,6,6,1,0,0,0,1,9,8,1,0,0,0,
    // row 13 -- thigh left
    0,0,1,6,6,1,0,0,0,0,1,1,0,0,0,0,
    // row 14 -- legs begin splitting (stride position)
    0,0,1,6,1,1,6,1,0,0,0,0,0,0,0,0,
    // row 15 -- stride open
    0,0,1,6,1,0,1,6,1,0,0,0,0,0,0,0,
    // row 16 -- legs
    0,0,1,6,1,0,1,6,1,0,0,0,0,0,0,0,
    // row 17 -- legs
    0,0,1,6,1,0,1,6,1,0,0,0,0,0,0,0,
    // row 18 -- shoes
    0,0,1,7,7,0,0,1,7,1,0,0,0,0,0,0,
    // row 19 -- shoe base
    0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,
};

// ── Glove sprite — 14 wide x 13 tall ─────────────────────────────────────────
// Open mitt facing LEFT — the pocket is toward col 1 so it catches the ball
// travelling from the pitcher on the left side of the plugin.
//
// Row layout:
//   0    : finger tips (two lobes separated by webbing notch)
//   1-2  : finger sections
//   3    : full palm width (fingers merged)
//   4    : webbing arch at col 5-6
//   5-6  : open pocket — interior shows dark (col 2-7 = outline/black)
//   7    : lower palm
//   8-9  : wrist taper
//   10-11: arm guard / sleeve
//   12   : cuff base
static const uint8_t kGlove[13 * 14] =
{
    // row 0  -- fingertip lobes separated by gap
    0,0,1,8,8,1,8,8,8,1,0,0,0,0,
    // row 1  -- finger sections with tan highlights
    0,1,8,9,8,8,9,8,8,8,1,0,0,0,
    // row 2  -- fingers join toward palm
    0,1,8,9,8,8,9,8,8,8,1,0,0,0,
    // row 3  -- full palm width
    0,1,8,8,8,8,8,8,8,8,1,0,0,0,
    // row 4  -- webbing arch
    0,1,8,8,8,1,1,8,8,8,1,0,0,0,
    // row 5  -- open pocket: interior (cols 1-7 are outline = dark recessed area)
    0,1,1,1,1,1,1,1,8,8,1,0,0,0,
    // row 6  -- pocket continues open
    0,1,1,1,1,1,1,1,8,8,1,0,0,0,
    // row 7  -- lower palm closes pocket
    0,1,8,8,8,8,8,8,8,8,1,0,0,0,
    // row 8  -- palm base / wrist top
    0,0,1,8,8,8,8,8,8,1,0,0,0,0,
    // row 9  -- wrist taper
    0,0,0,1,8,8,8,8,1,0,0,0,0,0,
    // row 10 -- arm guard (cream pants colour = sleeve)
    0,0,0,1,6,6,6,6,1,0,0,0,0,0,
    // row 11 -- arm guard
    0,0,0,1,6,6,6,6,1,0,0,0,0,0,
    // row 12 -- cuff base
    0,0,0,0,1,1,1,1,0,0,0,0,0,0,
};

// ── Public drawing functions ──────────────────────────────────────────────────

void drawPitcher (juce::Graphics& g, int x, int y, int scale)
{
    drawSprite (g, x, y, scale, kPitcher, 16, 20);
}

void drawGlove (juce::Graphics& g, int x, int y, int scale)
{
    drawSprite (g, x, y, scale, kGlove, 14, 13);
}

} // namespace PixelSprites
