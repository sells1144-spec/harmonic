#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

HMPSAudioProcessor::HMPSAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HMPS_PARAMS", createParameterLayout())
{
}

HMPSAudioProcessor::~HMPSAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout HMPSAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // 1. Power
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "power", "Power", true));

    // 2. DSP Enable (A/B Bypass)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "dspOn", "DSP Enable", true));

    // 3. Input Format (OPTICAL / AES / S/PDIF)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "inputFormat", "Input Format",
        juce::StringArray { "OPTICAL", "AES", "S/PDIF" }, 1));

    // 4. Sample Rate Selector
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "sampleRateMode", "Sample Rate Mode",
        juce::StringArray { "WC", "44.1K", "48K", "88.2K", "96K", "176.4K", "192K" }, 2));

    // 5. Process Mode (12-position bit depth / converter stage)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "processMode", "Process Mode",
        juce::StringArray {
            "24-BIT DIGITAL", "24-BIT A/D", "24-BIT D/A", "24-BIT ANA",
            "20-BIT DIGITAL", "20-BIT A/D", "20-BIT D/A", "20-BIT ANA",
            "16-BIT DIGITAL", "16-BIT A/D", "16-BIT D/A", "16-BIT ANA"
        }, 0));

    // 6. Input Gain (-24 dB to +12 dB)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "inputGain", "Input Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    // 7. Triode (0 - 10)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "triode", "Triode",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f));

    // 8. Pentode (0 - 10)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "pentode", "Pentode",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f));

    // 9. Tape (0 - 10)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "tape", "Tape",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f));

    // 10. Linear Phase 127-Tap FIR Enable
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "linPhase", "Linear Phase FIR", false));

    // 11. SSL 18 dB/oct Low Cut Enable
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "lowCutOn", "SSL Low Cut Enable", false));

    // 12. SSL 18 dB/oct Low Cut Frequency (16 Hz - 350 Hz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "lowCutFreq", "SSL Low Cut Freq",
        juce::NormalisableRange<float> (16.0f, 350.0f, 1.0f, 0.45f), 16.0f));

    // 13. dBFS Meter Calibration (-14 / -16 / -18 dBFS)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "dbfsCal", "dBFS Calibration",
        juce::StringArray { "-14 dBFS", "-16 dBFS", "-18 dBFS" }, 2));

    // 14. Clip Guard (-0.3 dBFS Brickwall Limiter)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "clipGuard", "Clip Guard", false));

    return { params.begin(), params.end() };
}

void HMPSAudioProcessor::updateHPFCoefficients (double sampleRate, float cutoffHz)
{
    static constexpr std::array<float, 3> hpfQs { 0.5412f, 1.0f, 1.3065f };
    for (int i = 0; i < 3; ++i)
    {
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass (
            sampleRate, juce::jlimit (16.0f, static_cast<float> (sampleRate * 0.45), cutoffHz), hpfQs[i]);
        hpfL[i].coefficients = coeffs;
        hpfR[i].coefficients = coeffs;
    }
    lastHpfFreq = cutoffHz;
}

void HMPSAudioProcessor::updateFIRKernel (double sampleRate, float cutoffHz)
{
    firKernel.assign (kFirTaps, 0.0f);
    const double fc = std::min (static_cast<double> (cutoffHz), sampleRate * 0.45) / sampleRate;
    const double mid = (kFirTaps - 1) / 2.0;
    const double pi = juce::MathConstants<double>::pi;
    double sum = 0.0;

    for (int i = 0; i < kFirTaps; ++i)
    {
        const double n = i - mid;
        const double sinc = (std::abs (n) < 1e-9) ? (2.0 * fc) : (std::sin (2.0 * pi * fc * n) / (pi * n));
        const double w = 0.42 - 0.5 * std::cos ((2.0 * pi * i) / (kFirTaps - 1))
                            + 0.08 * std::cos ((4.0 * pi * i) / (kFirTaps - 1));
        firKernel[i] = static_cast<float> (sinc * w);
        sum += firKernel[i];
    }
    if (std::abs (sum) > 1e-6)
    {
        const float inv = static_cast<float> (1.0 / sum);
        for (auto& v : firKernel) v *= inv;
    }
}

float HMPSAudioProcessor::processHarmonics (float x, float triode, float pentode, float tape)
{
    const float t = triode / 10.0f;
    const float p = pentode / 10.0f;
    const float tp = tape / 10.0f;

    if (t > 0.0f)
        x = x + t * 0.45f * (x * x) - t * 0.12f * (x * x * x);
    if (p > 0.0f)
        x = std::tanh (x * (1.0f + p * 2.2f)) / std::tanh (1.0f + p * 2.2f);
    if (tp > 0.0f)
        x = std::atan (x * (1.0f + tp * 1.9f)) / std::atan (1.0f + tp * 1.9f);

    return juce::jlimit (-1.0f, 1.0f, x);
}

void HMPSAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;
    for (int i = 0; i < 3; ++i)
    {
        hpfL[i].reset();
        hpfR[i].reset();
    }
    updateHPFCoefficients (sampleRate, apvts.getRawParameterValue ("lowCutFreq")->load());
    updateFIRKernel (sampleRate, 18000.0f);

    for (int ch = 0; ch < 2; ++ch)
    {
        firDelay[ch].assign (kFirTaps, 0.0f);
        firWritePos[ch] = 0;
    }
    clipEnv = 1.0f;
}

void HMPSAudioProcessor::releaseResources() {}

bool HMPSAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet()
        && (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

void HMPSAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const bool power      = apvts.getRawParameterValue ("power")->load() > 0.5f;
    const bool dspOn      = apvts.getRawParameterValue ("dspOn")->load() > 0.5f;
    const bool linPhase   = apvts.getRawParameterValue ("linPhase")->load() > 0.5f;
    const bool lowCutOn   = apvts.getRawParameterValue ("lowCutOn")->load() > 0.5f;
    const float lowCutHz  = apvts.getRawParameterValue ("lowCutFreq")->load();
    const bool clipGuard  = apvts.getRawParameterValue ("clipGuard")->load() > 0.5f;
    const float inGainDb  = apvts.getRawParameterValue ("inputGain")->load();
    const float triode    = apvts.getRawParameterValue ("triode")->load();
    const float pentode   = apvts.getRawParameterValue ("pentode")->load();
    const float tape      = apvts.getRawParameterValue ("tape")->load();
    const int calIdx      = static_cast<int> (apvts.getRawParameterValue ("dbfsCal")->load());

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    if (!power)
    {
        buffer.clear();
        peakL.store (0.0f);
        peakR.store (0.0f);
        return;
    }

    if (std::abs (lowCutHz - lastHpfFreq) > 0.5f)
        updateHPFCoefficients (currentSampleRate, lowCutHz);

    const float linGain = juce::Decibels::decibelsToGain (inGainDb);
    const float clipCeiling = juce::Decibels::decibelsToGain (-0.3f); // -0.3 dBFS
    const float calRefDb = (calIdx == 0) ? -14.0f : (calIdx == 1) ? -16.0f : -18.0f;
    const float calScale = juce::Decibels::decibelsToGain (-18.0f - calRefDb);

    float maxL = 0.0f;
    float maxR = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        for (int ch = 0; ch < std::min (numChannels, 2); ++ch)
        {
            float x = buffer.getSample (ch, s) * linGain;

            // SSL 18 dB/oct Low Cut (3 cascaded biquads)
            if (lowCutOn)
            {
                auto& filt = (ch == 0) ? hpfL : hpfR;
                for (int i = 0; i < 3; ++i)
                    x = filt[i].processSample (x);
            }

            // Harmonic WaveShaper (Triode / Pentode / Tape)
            if (dspOn)
                x = processHarmonics (x, triode, pentode, tape);

            // 127-Tap Linear Phase FIR Convolver
            if (linPhase)
            {
                auto& dly = firDelay[ch];
                int wp = firWritePos[ch];
                dly[wp] = x;

                float acc = 0.0f;
                int idx = wp;
                for (int k = 0; k < kFirTaps; ++k)
                {
                    acc += dly[idx] * firKernel[k];
                    if (--idx < 0) idx = kFirTaps - 1;
                }
                firWritePos[ch] = (wp + 1) % kFirTaps;
                x = acc;
            }

            // Clip Guard (-0.3 dBFS Brickwall Limiter)
            if (clipGuard)
            {
                const float ax = std::abs (x);
                const float target = (ax > clipCeiling) ? (clipCeiling / (ax + 1e-9f)) : 1.0f;
                const float coeff = (target < clipEnv) ? 0.5f : 0.002f;
                clipEnv += (target - clipEnv) * coeff;
                x *= clipEnv;
                x = juce::jlimit (-clipCeiling, clipCeiling, x);
            }

            buffer.setSample (ch, s, x);

            const float meterVal = std::abs (x) * calScale;
            if (ch == 0 && meterVal > maxL) maxL = meterVal;
            if (ch == 1 && meterVal > maxR) maxR = meterVal;
        }
    }

    peakL.store (maxL);
    peakR.store (maxR);
}

bool HMPSAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* HMPSAudioProcessor::createEditor() { return new HMPSAudioProcessorEditor (*this); }

const juce::String HMPSAudioProcessor::getName() const { return JucePlugin_Name; }
bool HMPSAudioProcessor::acceptsMidi() const { return false; }
bool HMPSAudioProcessor::producesMidi() const { return false; }
bool HMPSAudioProcessor::isMidiEffect() const { return false; }
double HMPSAudioProcessor::getTailLengthSeconds() const { return 0.01; }

int HMPSAudioProcessor::getNumPrograms() { return 1; }
int HMPSAudioProcessor::getCurrentProgram() { return 0; }
void HMPSAudioProcessor::setCurrentProgram (int) {}
const juce::String HMPSAudioProcessor::getProgramName (int) { return {}; }
void HMPSAudioProcessor::changeProgramName (int, const juce::String&) {}

void HMPSAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void HMPSAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HMPSAudioProcessor();
}
