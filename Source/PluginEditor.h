#pragma once
#include "PluginProcessor.h"

// Sage metal slim rack. Everything is laid out on a fixed 1800 px wide canvas and scaled to the window.
struct HmpsLook : juce::LookAndFeel_V4
{
    HmpsLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

struct ToggleSwitch : juce::ToggleButton
{
    void paintButton (juce::Graphics&, bool, bool) override;
};

struct Hotspot : juce::Button
{
    Hotspot() : juce::Button ({}) {}
    void paintButton (juce::Graphics&, bool, bool) override {}
};

struct ResetButton : juce::TextButton
{
    std::function<void()> onDouble;
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onDouble) onDouble(); }
};

class HmpsPanel : public juce::Component, private juce::Timer
{
public:
    explicit HmpsPanel (HmpsProcessor&);
    int designHeight() const { return open ? 470 : 230; }
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onDrawer;

private:
    using APVTS = juce::AudioProcessorValueTreeState;
    void timerCallback() override;
    void factoryReset();
    void buildBackground();
    void drawMeter (juce::Graphics&, int channel);
    void drawGraphs (juce::Graphics&);

    HmpsProcessor& proc;
    std::array<juce::Slider, 10> knobs;
    ToggleSwitch power, dsp, lin, lowCut, clip;
    ResetButton reset;
    juce::TextButton resetAll { "RESET ALL" };
    Hotspot nameplate;
    std::array<juce::TextButton, 8> jacks;
    juce::Label patchInfo;
    std::vector<std::unique_ptr<APVTS::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> buttonAtt;

    juce::Image background;
    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window { 2048, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 4096> fftData {};
    float needle[2] { -34.0f, -34.0f };
    bool over[2] {}, open = false;
};

class HmpsEditor : public juce::AudioProcessorEditor
{
public:
    explicit HmpsEditor (HmpsProcessor&);
    ~HmpsEditor() override { setLookAndFeel (nullptr); }
    void resized() override;

private:
    void applySize (int width);
    HmpsProcessor& proc;
    HmpsLook look;
    HmpsPanel panel;
};
