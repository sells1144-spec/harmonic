#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

class HMPSAudioProcessor : public juce::AudioProcessor
{
public:
    HMPSAudioProcessor();
    ~HMPSAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Thread-safe meter peaks for UI
    std::atomic<float> peakL { 0.0f };
    std::atomic<float> peakR { 0.0f };

private:
    static constexpr int kFirTaps = 127;

    void updateHPFCoefficients (double sampleRate, float cutoffHz);
    void updateFIRKernel (double sampleRate, float cutoffHz);
    static float processHarmonics (float x, float triode, float pentode, float tape);

    double currentSampleRate = 48000.0;

    // 3-stage cascaded biquad = 18 dB/oct SSL Butterworth High-Pass Filter
    using IIRFilter = juce::dsp::IIR::Filter<float>;
    std::array<IIRFilter, 3> hpfL;
    std::array<IIRFilter, 3> hpfR;
    float lastHpfFreq = -1.0f;

    // 127-Tap Blackman-windowed sinc Linear Phase FIR filter
    std::vector<float> firKernel;
    std::array<std::vector<float>, 2> firDelay;
    std::array<int, 2> firWritePos { 0, 0 };

    // Clip Guard (-0.3 dBFS brickwall limiter envelope)
    float clipEnv = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HMPSAudioProcessor)
};
