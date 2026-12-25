#include "PluginEditor.h"

namespace
{
constexpr int designW = 1800;
const juce::Colour ink (0xff111111), cream (0xffeee6d0), face (0xfff3e3c4), red (0xff99151a), plate (0xffd9d7cc);
const char* jackNames[8] = { "AES/EBU IN", "AES/EBU OUT", "S/PDIF IN", "S/PDIF OUT", "OPTICAL IN", "BNC WC IN", "ANALOG XLR IN", "ANALOG XLR OUT" };
const char* jackInfo[8] = {
    "AES/EBU XLR Input - Balanced 110 ohm digital input (up to 192 kHz).",
    "AES/EBU XLR Output - Balanced 110 ohm digital output with DSP/FIR processing.",
    "S/PDIF Coaxial Input - Unbalanced 75 ohm RCA digital input.",
    "S/PDIF Coaxial Output - Unbalanced 75 ohm RCA digital output.",
    "Optical TOSLINK Input - Fiber-optic S/PDIF receiver.",
    "BNC Word Clock Input - 75 ohm external master clock synchronization.",
    "Analog XLR Input - Balanced +4 dBu line-level input to A/D stage.",
    "Analog XLR Output - Balanced +4 dBu line-level output from D/A stage." };
const char* paramIds[10] = { "input", "testSource", "inputGain", "triode", "pentode", "tape", "lowCutFreq", "sampleRate", "process", "cal" };
const char* knobNames[10] = { "INPUT", "SOURCE", "DRIVE", "TRIODE", "PENTODE", "TAPE", "LOW CUT", "RATE", "PROCESS", "dBFS CAL" };
const char* knobMarks[10][3] = { { "OPT", "AES", "S/P" }, { "OFF", "SIN", "DEMO" }, { "-24", "", "+12" }, { "0", "5", "10" }, { "0", "5", "10" },
                                 { "0", "5", "10" }, { "16", "75", "350" }, { "WC", "", "192" }, { "24D", "", "16A" }, { "-14", "-16", "-18" } };

juce::Font font (float h) { return juce::Font (juce::FontOptions ("Arial Narrow", h, juce::Font::bold)); }
float rad (float deg) { return juce::degreesToRadians (deg); }

void label (juce::Graphics& g, const juce::String& s, float cx, float y, float h, juce::Colour c = ink, float w = 96)
{
    g.setColour (c);
    g.setFont (font (h));
    g.drawText (s, juce::Rectangle<float> (cx - w / 2, y, w, h + 4), juce::Justification::centred, false);
}

// brushed metal with bands of reflected light
void metal (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour a, juce::Colour b, juce::Colour c, juce::Colour d, juce::Colour e)
{
    juce::Graphics::ScopedSaveState save (g);
    juce::Path clip;
    clip.addRoundedRectangle (r, 10.0f);
    g.reduceClipRegion (clip);
    juce::ColourGradient grad (a, r.getX(), r.getY(), a, r.getRight(), r.getY() + r.getWidth() * 0.25f, false);
    grad.addColour (0.18, b); grad.addColour (0.31, c); grad.addColour (0.47, d); grad.addColour (0.63, b); grad.addColour (0.78, e);
    g.setGradientFill (grad);
    g.fillRect (r);
    for (float y = r.getY(); y < r.getBottom(); y += 3.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.11f));
        g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.07f));
        g.fillRect (r.getX(), y + 1.0f, r.getWidth(), 1.0f);
    }
}

void shinyDisc (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - r + 1, cy - r + 3, 2 * r, 2 * r);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffafafa), cx - r, cy - r, juce::Colour (0xff555555), cx + r, cy + r, false));
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
}
}

HmpsLook::HmpsLook()
{
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151515));
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f6b55));
    setColour (juce::TextButton::textColourOffId, juce::Colour (0xffeeeeee));
}

void HmpsLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    const float cx = x + w * 0.5f, cy = y + h * 0.5f, r = 25.0f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - r + 7, cy - r + 9, 2 * r, 2 * r);

    // knurled black skirt
    g.setColour (juce::Colour (0xff08090a));
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
    g.setColour (juce::Colour (0xff4a4c4e));
    for (int i = 0; i < 30; ++i)
    {
        juce::Path p;
        p.addPieSegment (cx - r, cy - r, 2 * r, 2 * r, rad (i * 12.0f), rad (i * 12.0f + 5.0f), 0.0f);
        g.fillPath (p);
    }

    // machined aluminium cap: the light stays put while the pointer turns
    const float c = r * 0.74f;
    const float at[8] = { 0, 45, 100, 160, 215, 270, 320, 360 };
    const juce::uint32 col[8] = { 0xfff7f8f8, 0xff73777b, 0xffdfe2e4, 0xff5f6367, 0xfffbfcfc, 0xff7b8084, 0xffe6e8ea, 0xfff7f8f8 };
    for (int seg = 0; seg < 7; ++seg)
        for (float d = at[seg]; d < at[seg + 1]; d += 5.0f)
        {
            juce::Path p;
            p.addPieSegment (cx - c, cy - c, 2 * c, 2 * c, rad (d + 20), rad (d + 26), 0.0f);
            g.setColour (juce::Colour (col[seg]).interpolatedWith (juce::Colour (col[seg + 1]), (d - at[seg]) / (at[seg + 1] - at[seg])));
            g.fillPath (p);
        }
    for (float ring = 3.0f; ring < c; ring += 2.5f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawEllipse (cx - ring, cy - ring, 2 * ring, 2 * ring, 0.6f);
    }
    g.setColour (juce::Colour (0xff555555));
    g.drawEllipse (cx - c, cy - c, 2 * c, 2 * c, 1.0f);

    const auto turn = juce::AffineTransform::rotation (a0 + pos * (a1 - a0)).translated (cx, cy);
    juce::Path tip;
    tip.addTriangle (0.0f, -29.0f, 6.0f, -17.0f, -6.0f, -17.0f);
    g.setColour (ink);
    g.fillPath (tip, turn);
    g.setColour (cream);
    g.strokePath (tip, juce::PathStrokeType (1.6f), turn);
    juce::Path line;
    line.addRoundedRectangle (-2.1f, -17.0f, 4.2f, 14.0f, 2.0f);
    g.setColour (ink);
    g.fillPath (line, turn);
}

void ToggleSwitch::paintButton (juce::Graphics& g, bool, bool)
{
    const float cx = getWidth() * 0.5f, cy = getHeight() * 0.5f;
    shinyDisc (g, cx, cy, 13.0f);
    const juce::Rectangle<float> bat (cx - 5, getToggleState() ? cy - 19 : cy + 1, 10, 19);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (bat.translated (3, 4), 5);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, bat.getX(), 0, juce::Colour (0xff666666), bat.getRight(), 0, false));
    g.fillRoundedRectangle (bat, 5);
}

HmpsPanel::HmpsPanel (HmpsProcessor& p) : proc (p)
{
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        addAndMakeVisible (k);
        k.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        k.setRotaryParameters (rad (230), rad (490), true);
        k.setPopupDisplayEnabled (true, false, this);
        sliderAtt.push_back (std::make_unique<APVTS::SliderAttachment> (proc.apvts, paramIds[i], k));
    }
    auto toggle = [this] (ToggleSwitch& b, const char* id)
    {
        addAndMakeVisible (b);
        buttonAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (proc.apvts, id, b));
    };
    toggle (power, "power"); toggle (dsp, "dsp"); toggle (lin, "linPhase"); toggle (lowCut, "lowCutOn"); toggle (clip, "clipGuard");

    addAndMakeVisible (reset);
    addAndMakeVisible (resetAll);
    addAndMakeVisible (nameplate);
    reset.setButtonText ("RESET");
    reset.onClick = [this] { over[0] = over[1] = false; };
    reset.onDouble = [this] { factoryReset(); };
    resetAll.onClick = [this] { factoryReset(); };
    nameplate.onClick = [this] { open = ! open; buildBackground(); if (onDrawer) onDrawer(); };

    for (size_t i = 0; i < jacks.size(); ++i)
    {
        addChildComponent (jacks[i]);
        jacks[i].setButtonText (jackNames[i]);
        jacks[i].onClick = [this, i] { patchInfo.setText (jackInfo[i], juce::dontSendNotification); };
    }
    addChildComponent (patchInfo);
    patchInfo.setColour (juce::Label::textColourId, ink);
    patchInfo.setMinimumHorizontalScale (0.6f);
    patchInfo.setText ("Click a connector to inspect signal routing.", juce::dontSendNotification);

    buildBackground();
    startTimerHz (30);
}

void HmpsPanel::resized()
{
    for (int i = 0; i < 10; ++i) knobs[(size_t) i].setBounds (470 + i * 96 - 36, 124 - 36, 72, 72);
    power.setBounds (91 - 24, 140 - 24, 48, 48);
    ToggleSwitch* sw[4] = { &dsp, &lin, &lowCut, &clip };
    for (int i = 0; i < 4; ++i) sw[i]->setBounds (1438 + (i % 2) * 66 - 24, 66 + (i / 2) * 90 - 24, 48, 48);
    nameplate.setBounds (1556, 40, 176, 92);
    reset.setBounds (1556, 146, 84, 34);
    resetAll.setBounds (1648, 146, 84, 34);
    for (int i = 0; i < 8; ++i) jacks[(size_t) i].setBounds (1300 + (i % 2) * 222, 250 + (i / 2) * 44, 214, 36);
    patchInfo.setBounds (1300, 430, 440, 28);
    for (auto& j : jacks) j.setVisible (open);
    patchInfo.setVisible (open);
}

void HmpsPanel::buildBackground()
{
    background = juce::Image (juce::Image::ARGB, designW * 2, designHeight() * 2, true);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (2.0f));
    g.fillAll (juce::Colours::black);

    for (int unit = 0; unit < (open ? 2 : 1); ++unit)
    {
        const float y = unit * 234.0f, h = unit == 0 ? 230.0f : 236.0f;
        metal (g, { 0, y, (float) designW, h }, juce::Colour (0xff6f827a), juce::Colour (0xff9fb2a9), juce::Colour (0xffd9e6df),
               juce::Colour (0xff8ca096), juce::Colour (0xffc3d3cb));
        for (float x : { 0.0f, designW - 52.0f })
        {
            metal (g, { x, y, 52, h }, juce::Colour (0xff7c807e), juce::Colour (0xffc4c9c6), juce::Colour (0xfff4f6f5),
                   juce::Colour (0xff9ba19e), juce::Colour (0xffdde1df));
            g.setColour (juce::Colours::black);
            g.fillRoundedRectangle (x + 11, y + 22, 30, 20, 10);
            g.fillRoundedRectangle (x + 11, y + h - 42, 30, 20, 10);
            shinyDisc (g, x + 26, y + h / 2, 9);
            g.setColour (ink);
            g.drawLine (x + 20, y + h / 2 - 3, x + 32, y + h / 2 + 3, 2.5f);
        }
    }

    // lamp bezel and labels
    g.setColour (juce::Colour (0xff161616));
    g.fillEllipse (72, 42, 38, 38);
    label (g, "POWER", 91, 170, 11);

    for (int i = 0; i < 10; ++i)
    {
        const float cx = 470.0f + i * 96, cy = 124, r = 25;
        g.setColour (ink);
        for (int t = 0; t < 11; ++t)
        {
            const float a = rad (-130.0f + t * 26.0f);
            g.drawLine (cx + std::sin (a) * (r + 5), cy - std::cos (a) * (r + 5), cx + std::sin (a) * (r + 12), cy - std::cos (a) * (r + 12), 2.0f);
        }
        for (int m = 0; m < 3; ++m)
        {
            const float a = rad ((m - 1) * 130.0f);
            label (g, knobMarks[i][m], cx + std::sin (a) * (r + 19), cy - std::cos (a) * (r + 20) - 6, 11, ink, 40);
        }
        label (g, knobNames[i], cx, 42, 13);
    }
    const char* names[4] = { "DSP", "LIN PH", "LOW CUT", "CLIP" };
    for (int i = 0; i < 4; ++i) label (g, names[i], 1438.0f + (i % 2) * 66, 66.0f + (i / 2) * 90 + 22, 11, ink, 66);

    // VU meters
    for (int c = 0; c < 2; ++c)
    {
        const float x = c == 0 ? 132.0f : 280.0f;
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (x + 6, 35, 136, 174, 7);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3a), x, 28, juce::Colours::black, x + 40, 90, false));
        g.fillRoundedRectangle (x, 28, 136, 174, 7);
        g.setColour (face);
        g.fillRoundedRectangle (x + 8, 38, 120, 128, 10);
        juce::Path arc, hot;
        arc.addCentredArc (x + 68, 168, 96, 96, 0, rad (-30), rad (30), true);
        hot.addCentredArc (x + 68, 168, 93, 93, 0, rad (14), rad (30), true);
        g.setColour (ink);
        g.strokePath (arc, juce::PathStrokeType (1.5f));
        g.setColour (red);
        g.strokePath (hot, juce::PathStrokeType (6.0f));
        const char* marks[5] = { "-30", "-10", "-3", "0", "+3" };
        const float angles[5] = { -30, -13, 2, 15, 30 };
        for (int i = 0; i < 5; ++i)
            label (g, marks[i], x + 68 + std::sin (rad (angles[i])) * 108, 168 - std::cos (rad (angles[i])) * 108 - 6, 11, ink, 24);
        label (g, "VU", x + 68, 100, 22);
        label (g, c == 0 ? "L" : "R", x + 68, 126, 11);
        shinyDisc (g, x + 68, 184, 8);
    }

    // nameplate
    g.setColour (juce::Colour (0xffa9a89f));
    g.fillRoundedRectangle (1556, 40, 176, 92, 5);
    g.setColour (juce::Colour (0xff211d18));
    g.fillRoundedRectangle (1560, 44, 168, 84, 3);
    label (g, "H M P S", 1644, 47, 26, plate, 168);
    label (g, "HARMONIC PROCESSOR", 1644, 79, 12, plate, 168);
    label (g, open ? "click to close" : "click for graphs / rear I/O", 1644, 113, 10, plate.withAlpha (0.7f), 168);

    if (open)
    {
        label (g, "TRANSFER CURVE", 360, 240, 13, ink, 300);
        label (g, "SPECTRUM - HPF - PHASE", 980, 240, 13, ink, 300);
        g.setColour (juce::Colour (0xff10140f));
        g.fillRoundedRectangle (70, 260, 580, 196, 6);
        g.fillRoundedRectangle (690, 260, 580, 196, 6);
    }
    repaint();
}

void HmpsPanel::drawMeter (juce::Graphics& g, int c)
{
    const float x = c == 0 ? 132.0f : 280.0f;
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion ((int) x + 8, 38, 120, 128);
    g.setColour (ink);
    g.drawLine (x + 68, 168, x + 68 + std::sin (rad (needle[c])) * 100, 168 - std::cos (rad (needle[c])) * 100, 2.0f);
    g.setColour (juce::Colour (0xffa08a5c));
    g.fillEllipse (x + 50, 150, 36, 36);
    g.setColour (over[c] ? juce::Colours::red : juce::Colour (0xff5a2a22));
    g.fillEllipse (x + 112, 44, 9, 9);
    juce::Path glare; // glass reflection
    glare.startNewSubPath (x + 8, 38);
    glare.lineTo (x + 94, 38);
    glare.quadraticTo (x + 60, 84, x + 8, 104);
    glare.closeSubPath();
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.fillPath (glare);
}

void HmpsPanel::paint (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());
    const bool on = proc.param ("power") > 0.5f;

    if (on)
    {
        g.setColour (juce::Colour (0x55e8401f));
        g.fillEllipse (69, 39, 44, 44);
    }
    g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xffffb38a) : juce::Colour (0xff7a4a40), 85, 54,
                                             on ? juce::Colour (0xff8d0f00) : juce::Colour (0xff2a0a05), 105, 76, true));
    g.fillEllipse (77, 47, 28, 28);

    drawMeter (g, 0);
    drawMeter (g, 1);
    for (int i = 0; i < 10; ++i)
        label (g, proc.apvts.getParameter (paramIds[i])->getCurrentValueAsText(), 470.0f + i * 96, 174, 12, ink, 94);
    label (g, proc.apvts.getParameter ("process")->getCurrentValueAsText(), 1644, 96, 11, plate, 168);
    if (open) drawGraphs (g);
}

void HmpsPanel::drawGraphs (juce::Graphics& g)
{
    const juce::Rectangle<float> a (76, 264, 568, 188), b (696, 264, 568, 188);
    const float t = proc.param ("triode") / 10, p = proc.param ("pentode") / 10, tp = proc.param ("tape") / 10;
    juce::Path curve;
    for (int i = 0; i <= 284; ++i)
    {
        const float x = i / 142.0f - 1.0f;
        const juce::Point<float> pt (a.getX() + i * 2.0f, a.getCentreY() - hmps::shape (x, t, p, tp) * a.getHeight() * 0.44f);
        if (i == 0) curve.startNewSubPath (pt); else curve.lineTo (pt);
    }
    g.setColour (proc.param ("dsp") > 0.5f ? face : juce::Colours::grey);
    g.strokePath (curve, juce::PathStrokeType (2.5f));

    const int start = proc.scopePos.load();
    fftData.fill (0);
    for (int i = 0; i < 2048; ++i) fftData[(size_t) i] = proc.scope[(size_t) ((start + i) % 2048)].load();
    window.multiplyWithWindowingTable (fftData.data(), 2048);
    fft.performFrequencyOnlyForwardTransform (fftData.data());
    g.setColour (juce::Colour (0xff7fb59c));
    for (int i = 0; i < 48; ++i)
    {
        const int bin = (int) (std::pow (i / 48.0f, 2.2f) * 768);
        const float db = juce::Decibels::gainToDecibels (fftData[(size_t) bin] / 512.0f, -100.0f);
        const float h = juce::jlimit (0.0f, 1.0f, (db + 90.0f) / 90.0f) * b.getHeight() * 0.9f;
        g.fillRect (b.getX() + i * b.getWidth() / 48 + 1, b.getBottom() - h, b.getWidth() / 48 - 2, h);
    }
    if (proc.param ("lowCutOn") > 0.5f)
    {
        juce::Path hp;
        for (int x = 0; x <= (int) b.getWidth(); ++x)
        {
            const float freq = 20.0f * std::pow (1000.0f, x / b.getWidth());
            const float mag = 1.0f / std::sqrt (1.0f + std::pow (proc.param ("lowCutFreq") / freq, 6.0f));
            const juce::Point<float> pt (b.getX() + x, b.getBottom() - mag * b.getHeight() * 0.78f - b.getHeight() * 0.1f);
            if (x == 0) hp.startNewSubPath (pt); else hp.lineTo (pt);
        }
        g.setColour (juce::Colour (0xfff59e0b));
        g.strokePath (hp, juce::PathStrokeType (2.2f));
    }
    if (proc.param ("linPhase") > 0.5f)
    {
        const float dashes[2] = { 5.0f, 4.0f };
        g.setColour (juce::Colours::cyan);
        g.drawDashedLine ({ b.getX(), b.getY() + 52, b.getRight(), b.getY() + 52 }, dashes, 2, 1.8f);
    }
    const double ms = proc.getSampleRate() > 0 ? 1000.0 * proc.getLatencySamples() / proc.getSampleRate() : 0.0;
    label (g, "Latency " + juce::String (ms, 2) + " ms", 1180, 240, 12, ink, 170);
}

void HmpsPanel::timerCallback()
{
    const bool on = proc.param ("power") > 0.5f;
    const float cal = -14.0f - 2.0f * proc.param ("cal");
    const float dbs[6] = { -60, -30, -10, -3, 0, 3 }, angles[6] = { -34, -30, -13, 2, 15, 30 };
    for (int c = 0; c < 2; ++c)
    {
        const float rms = on ? proc.rms[c].load() : 0.0f;
        const float vu = juce::jlimit (-60.0f, 3.0f, juce::Decibels::gainToDecibels (rms * 1.4142f, -100.0f) - cal);
        float target = angles[0];
        for (int i = 0; i < 5; ++i)
            if (vu > dbs[i]) target = juce::jmap (juce::jmin (vu, dbs[i + 1]), dbs[i], dbs[i + 1], angles[i], angles[i + 1]);
        needle[c] += 0.25f * (target - needle[c]);
        const float level = juce::jmin (1.0f, rms * 2.2f * std::pow (10.0f, (-18.0f - cal) / 20.0f));
        if (level > (proc.param ("clipGuard") > 0.5f ? 1.05f : 0.96f)) over[c] = true;
    }
    const int in = (int) proc.param ("input"), rate = (int) proc.param ("sampleRate");
    const bool active[8] = { in == 1, true, in == 2, false, in == 0, rate == 0, false, true };
    for (size_t i = 0; i < jacks.size(); ++i) jacks[i].setToggleState (on && active[i], juce::dontSendNotification);
    repaint();
}

void HmpsPanel::factoryReset()
{
    // power, input format and test source are left alone, as in the web app
    for (auto* id : { "inputGain", "lowCutOn", "lowCutFreq", "linPhase", "cal", "clipGuard", "dsp",
                      "sampleRate", "triode", "pentode", "tape", "process" })
    {
        auto* p = proc.apvts.getParameter (id);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
    over[0] = over[1] = false;
}

HmpsEditor::HmpsEditor (HmpsProcessor& p) : AudioProcessorEditor (p), proc (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    setResizable (true, true);
    panel.onDrawer = [this] { applySize (getWidth()); };
    applySize ((int) proc.apvts.state.getProperty ("uiWidth", 1350));
}

void HmpsEditor::applySize (int width)
{
    const double ratio = (double) designW / panel.designHeight();
    getConstrainer()->setFixedAspectRatio (ratio);
    setResizeLimits (900, juce::roundToInt (900 / ratio), 2400, juce::roundToInt (2400 / ratio));
    width = juce::jlimit (900, 2400, width);
    setSize (width, juce::roundToInt (width / ratio));
    resized();
}

void HmpsEditor::resized()
{
    if (getWidth() == 0) return;
    panel.setTransform (juce::AffineTransform::scale (getWidth() / (float) designW));
    panel.setBounds (0, 0, designW, panel.designHeight());
    panel.resized();
    proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
}
