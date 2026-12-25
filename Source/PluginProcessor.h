#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"

class HmpsProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    HmpsProcessor();
    ~HmpsProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HMPS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    static constexpr int scopeSize = 2048;
    std::array<std::atomic<float>, scopeSize> scope {};
    std::atomic<int> scopePos { 0 };
    std::atomic<float> rms[2] { { 0.0f }, { 0.0f } };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override { setLatencySamples (wantedLatency.load()); }
    void processChunk (juce::AudioBuffer<float>&, int start, int num);

    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    hmps::Biquad hp1[2], hp2[2];
    hmps::Fir fir[2];
    hmps::Limiter limiter;
    hmps::TestSource test;
    juce::SmoothedValue<float> drive, power, hpfMix, firMix, clipMix, dspMix, triode, pentode, tape, cut;
    std::atomic<int> wantedLatency { 0 };
    int maxChunk = 512, osLatency = 0, meterCount = 0, lastSource = 0;
    float meterSum[2] {};
};
