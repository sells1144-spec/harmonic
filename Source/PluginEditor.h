#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class HMPSAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HMPSAudioProcessorEditor (HMPSAudioProcessor&);
    ~HMPSAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    HMPSAudioProcessor& audioProcessor;

    // Rotary knobs
    juce::Slider inputGainSlider, triodeSlider, pentodeSlider, tapeSlider, lowCutFreqSlider;
    juce::Label  inputGainLabel, triodeLabel, pentodeLabel, tapeLabel, lowCutFreqLabel;

    // Combo selectors
    juce::ComboBox inputFormatBox, sampleRateBox, processModeBox, calBox;
    juce::Label    inputFormatLabel, sampleRateLabel, processModeLabel, calLabel;

    // Toggle buttons
    juce::ToggleButton powerBtn, dspOnBtn, linPhaseBtn, lowCutOnBtn, clipGuardBtn;

    // APVTS Attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> inputGainAtt, triodeAtt, pentodeAtt, tapeAtt, lowCutFreqAtt;
    std::unique_ptr<ComboAtt>  inputFormatAtt, sampleRateAtt, processModeAtt, calAtt;
    std::unique_ptr<ButtonAtt> powerAtt, dspOnAtt, linPhaseAtt, lowCutOnAtt, clipGuardAtt;

    float meterL = 0.0f;
    float meterR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HMPSAudioProcessorEditor)
};
