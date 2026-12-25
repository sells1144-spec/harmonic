#include "PluginEditor.h"

HMPSAudioProcessorEditor::HMPSAudioProcessorEditor (HMPSAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff2dd4bf));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xfffef08a));
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (s);

        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        l.setColour (juce::Label::textColourId, juce::Colour (0xffe6d7be));
        addAndMakeVisible (l);
    };

    setupKnob (inputGainSlider, triodeLabel, "INPUT GAIN");
    triodeLabel.setText ("TRIODE", juce::dontSendNotification);
    setupKnob (inputGainSlider, inputGainLabel, "INPUT GAIN");
    setupKnob (triodeSlider,    triodeLabel,    "TRIODE");
    setupKnob (pentodeSlider,   pentodeLabel,   "PENTODE");
    setupKnob (tapeSlider,      tapeLabel,      "TAPE");
    setupKnob (lowCutFreqSlider, lowCutFreqLabel, "SSL HPF (Hz)");

    auto setupCombo = [this] (juce::ComboBox& c, juce::Label& l, const juce::String& text, const juce::StringArray& items)
    {
        c.addItemList (items, 1);
        addAndMakeVisible (c);
        l.setText (text, juce::dontSendNotification);
        l.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        l.setColour (juce::Label::textColourId, juce::Colour (0xffc89d54));
        addAndMakeVisible (l);
    };

    setupCombo (inputFormatBox, inputFormatLabel, "INPUT FORMAT", { "OPTICAL", "AES", "S/PDIF" });
    setupCombo (sampleRateBox,  sampleRateLabel,  "SAMPLE RATE",  { "WC", "44.1K", "48K", "88.2K", "96K", "176.4K", "192K" });
    setupCombo (processModeBox, processModeLabel, "PROCESS MODE", {
        "24-BIT DIGITAL", "24-BIT A/D", "24-BIT D/A", "24-BIT ANA",
        "20-BIT DIGITAL", "20-BIT A/D", "20-BIT D/A", "20-BIT ANA",
        "16-BIT DIGITAL", "16-BIT A/D", "16-BIT D/A", "16-BIT ANA"
    });
    setupCombo (calBox, calLabel, "dBFS CAL", { "-14 dBFS", "-16 dBFS", "-18 dBFS" });

    auto setupToggle = [this] (juce::ToggleButton& b, const juce::String& text)
    {
        b.setButtonText (text);
        b.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe6d7be));
        addAndMakeVisible (b);
    };

    setupToggle (powerBtn,     "POWER");
    setupToggle (dspOnBtn,     "DSP ON");
    setupToggle (linPhaseBtn,  "LIN PHASE 127-TAP FIR");
    setupToggle (lowCutOnBtn,  "SSL 18dB/OCT HPF");
    setupToggle (clipGuardBtn, "CLIP GUARD (-0.3 dBFS)");

    auto& apvts = audioProcessor.apvts;
    inputGainAtt   = std::make_unique<SliderAtt> (apvts, "inputGain",      inputGainSlider);
    triodeAtt      = std::make_unique<SliderAtt> (apvts, "triode",         triodeSlider);
    pentodeAtt     = std::make_unique<SliderAtt> (apvts, "pentode",        pentodeSlider);
    tapeAtt        = std::make_unique<SliderAtt> (apvts, "tape",           tapeSlider);
    lowCutFreqAtt  = std::make_unique<SliderAtt> (apvts, "lowCutFreq",     lowCutFreqSlider);

    inputFormatAtt = std::make_unique<ComboAtt>  (apvts, "inputFormat",    inputFormatBox);
    sampleRateAtt  = std::make_unique<ComboAtt>  (apvts, "sampleRateMode", sampleRateBox);
    processModeAtt = std::make_unique<ComboAtt>  (apvts, "processMode",    processModeBox);
    calAtt         = std::make_unique<ComboAtt>  (apvts, "dbfsCal",        calBox);

    powerAtt       = std::make_unique<ButtonAtt> (apvts, "power",          powerBtn);
    dspOnAtt       = std::make_unique<ButtonAtt> (apvts, "dspOn",          dspOnBtn);
    linPhaseAtt    = std::make_unique<ButtonAtt> (apvts, "linPhase",       linPhaseBtn);
    lowCutOnAtt    = std::make_unique<ButtonAtt> (apvts, "lowCutOn",       lowCutOnBtn);
    clipGuardAtt   = std::make_unique<ButtonAtt> (apvts, "clipGuard",      clipGuardBtn);

    setSize (860, 320);
    startTimerHz (30);
}

HMPSAudioProcessorEditor::~HMPSAudioProcessorEditor()
{
    stopTimer();
}

void HMPSAudioProcessorEditor::timerCallback()
{
    meterL = std::max (audioProcessor.peakL.load(), meterL * 0.85f);
    meterR = std::max (audioProcessor.peakR.load(), meterR * 0.85f);
    repaint (24, 52, getWidth() - 48, 36);
}

void HMPSAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff14110d));

    // Top rack header bar
    g.setColour (juce::Colour (0xff1f1912));
    g.fillRoundedRectangle (12.0f, 10.0f, static_cast<float> (getWidth() - 24), 34.0f, 6.0f);
    g.setColour (juce::Colour (0xff2dd4bf));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("HMPS  |  AD/DA CONVERTER & HARMONIC PROCESSOR  (VST3)", 24, 10, getWidth() - 48, 34, juce::Justification::centredLeft);

    // Dual 24-segment LED Meter
    auto drawMeter = [&] (int y, float level, const juce::String& ch)
    {
        g.setColour (juce::Colour (0xffd6c8ad));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (ch, 24, y, 16, 12, juce::Justification::centredLeft);

        const int startX = 44;
        const int segCount = 24;
        const int segGap = 3;
        const int totalW = getWidth() - 68;
        const int segW = (totalW - (segCount - 1) * segGap) / segCount;
        const int lit = static_cast<int> (std::round (juce::jlimit (0.0f, 1.0f, level) * segCount));

        for (int i = 0; i < segCount; ++i)
        {
            const bool on = i < lit;
            juce::Colour c = (i == 23) ? juce::Colour (on ? 0xffef4444 : 0xff2a1414)
                           : (i >= 20) ? juce::Colour (on ? 0xffeab308 : 0xff262313)
                                       : juce::Colour (on ? 0xff22c55e : 0xff17231b);
            g.setColour (c);
            g.fillRoundedRectangle (static_cast<float> (startX + i * (segW + segGap)), static_cast<float> (y),
                                    static_cast<float> (segW), 11.0f, 2.0f);
        }
    };

    drawMeter (54, meterL, "L");
    drawMeter (70, meterR, "R");
}

void HMPSAudioProcessorEditor::resized()
{
    const int knobW = 110;
    const int knobH = 100;
    const int yKnobs = 110;

    inputGainLabel.setBounds  (24,            yKnobs - 18, knobW, 18);
    inputGainSlider.setBounds (24,            yKnobs,      knobW, knobH);

    triodeLabel.setBounds     (24 + 130,      yKnobs - 18, knobW, 18);
    triodeSlider.setBounds    (24 + 130,      yKnobs,      knobW, knobH);

    pentodeLabel.setBounds    (24 + 260,      yKnobs - 18, knobW, 18);
    pentodeSlider.setBounds   (24 + 260,      yKnobs,      knobW, knobH);

    tapeLabel.setBounds       (24 + 390,      yKnobs - 18, knobW, 18);
    tapeSlider.setBounds      (24 + 390,      yKnobs,      knobW, knobH);

    lowCutFreqLabel.setBounds (24 + 520,      yKnobs - 18, knobW, 18);
    lowCutFreqSlider.setBounds(24 + 520,      yKnobs,      knobW, knobH);

    // Right side selectors
    const int xSel = 670;
    inputFormatLabel.setBounds (xSel, 92,  160, 14);
    inputFormatBox.setBounds   (xSel, 108, 160, 24);

    sampleRateLabel.setBounds  (xSel, 138, 160, 14);
    sampleRateBox.setBounds    (xSel, 154, 160, 24);

    processModeLabel.setBounds (xSel, 184, 160, 14);
    processModeBox.setBounds   (xSel, 200, 160, 24);

    calLabel.setBounds         (xSel, 230, 160, 14);
    calBox.setBounds           (xSel, 246, 160, 24);

    // Bottom toggle strip
    const int yTog = 262;
    powerBtn.setBounds     (24,  yTog, 90,  28);
    dspOnBtn.setBounds     (118, yTog, 90,  28);
    linPhaseBtn.setBounds  (212, yTog, 165, 28);
    lowCutOnBtn.setBounds  (382, yTog, 140, 28);
    clipGuardBtn.setBounds (525, yTog, 145, 28);
}
