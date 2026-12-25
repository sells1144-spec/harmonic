#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using APC = juce::AudioParameterChoice;

juce::AudioProcessorValueTreeState::ParameterLayout HmpsProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto id = [] (const char* s) { return juce::ParameterID { s, 1 }; };
    auto text = [] (std::function<juce::String (float)> f)
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([f] (float v, int) { return f (v); });
    };
    auto amount = text ([] (float v) { return juce::String (v, 1); });

    l.add (std::make_unique<APB> (id ("power"), "Power", true));
    l.add (std::make_unique<APC> (id ("input"), "Input Format", juce::StringArray { "OPTICAL", "AES", "S/PDIF" }, 1));
    l.add (std::make_unique<APB> (id ("dsp"), "DSP", true));
    l.add (std::make_unique<APB> (id ("linPhase"), "Linear Phase", false));
    l.add (std::make_unique<APB> (id ("lowCutOn"), "Low Cut", false));
    juce::NormalisableRange<float> hz (16.0f, 350.0f,
        [] (float a, float b, float n) { return a * std::pow (b / a, n); },
        [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); },
        [] (float a, float b, float v) { return juce::jlimit (a, b, std::round (v)); });
    l.add (std::make_unique<APF> (id ("lowCutFreq"), "Low Cut Freq", hz, 16.0f,
        text ([] (float v) { return juce::String (juce::roundToInt (v)) + " Hz"; })));
    l.add (std::make_unique<APC> (id ("cal"), "dBFS Calibration", juce::StringArray { "-14 dBFS", "-16 dBFS", "-18 dBFS" }, 2));
    l.add (std::make_unique<APB> (id ("clipGuard"), "Clip Guard", false));
    l.add (std::make_unique<APF> (id ("inputGain"), "Input Gain", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.5f), 0.0f,
        text ([] (float v) { return (v >= 0 ? "+" : "") + juce::String (v, 1) + " dB"; })));
    l.add (std::make_unique<APC> (id ("sampleRate"), "Sample Rate",
        juce::StringArray { "WC", "44.1K", "48K", "88.2K", "96K", "176.4K", "192K" }, 2));
    for (auto* n : { "triode", "pentode", "tape" })
        l.add (std::make_unique<APF> (id (n), juce::String (n).substring (0, 1).toUpperCase() + juce::String (n).substring (1),
                                      juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f, amount));
    juce::StringArray modes;
    for (auto* bits : { "24-BIT", "20-BIT", "16-BIT" })
        for (auto* m : { "DIGITAL", "A/D", "D/A", "ANA" })
            modes.add (juce::String (bits) + " " + m);
    l.add (std::make_unique<APC> (id ("process"), "Process", modes, 0));
    l.add (std::make_unique<APC> (id ("testSource"), "Test Source", juce::StringArray { "Off", "Sine 220 Hz", "Demo Groove" }, 0));
    return l;
}

HmpsProcessor::HmpsProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HMPS", layout()) {}

bool HmpsProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && b.getMainInputChannelSet() == out;
}

void HmpsProcessor::prepareToPlay (double sr, int block)
{
    using OS = juce::dsp::Oversampling<float>;
    maxChunk = juce::jmax (1, block);
    os = std::make_unique<OS> ((size_t) juce::jmax (1, getTotalNumOutputChannels()), 2,
                               OS::filterHalfBandFIREquiripple, true, true);
    os->initProcessing ((size_t) maxChunk);
    osLatency = juce::roundToInt (os->getLatencyInSamples());

    for (int c = 0; c < 2; ++c) { hp1[c].reset(); hp2[c].reset(); fir[c].design (sr, 18000.0); }
    limiter.prepare (sr);
    test.prepare (sr);
    for (auto* s : { &drive, &power, &hpfMix, &firMix, &clipMix, &dspMix, &triode, &pentode, &tape, &cut })
        s->reset (sr, 0.02);

    const bool on = param ("power") > 0.5f;
    drive.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (param ("inputGain")));
    power.setCurrentAndTargetValue (on ? 0.9f : 0.0f);
    hpfMix.setCurrentAndTargetValue (param ("lowCutOn"));
    firMix.setCurrentAndTargetValue (param ("linPhase"));
    clipMix.setCurrentAndTargetValue (param ("clipGuard"));
    dspMix.setCurrentAndTargetValue (param ("dsp"));
    triode.setCurrentAndTargetValue (param ("triode") / 10);
    pentode.setCurrentAndTargetValue (param ("pentode") / 10);
    tape.setCurrentAndTargetValue (param ("tape") / 10);
    cut.setCurrentAndTargetValue (param ("lowCutFreq"));

    wantedLatency = osLatency + (param ("linPhase") > 0.5f ? hmps::firDelay : 0);
    setLatencySamples (wantedLatency.load());
}

void HmpsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (os == nullptr) return;
    const bool on = param ("power") > 0.5f;

    drive.setTargetValue (juce::Decibels::decibelsToGain (param ("inputGain")));
    power.setTargetValue (on ? 0.9f : 0.0f);
    hpfMix.setTargetValue (param ("lowCutOn"));
    firMix.setTargetValue (on ? param ("linPhase") : 0.0f);
    clipMix.setTargetValue (on ? param ("clipGuard") : 0.0f);
    dspMix.setTargetValue (on ? param ("dsp") : 0.0f);
    triode.setTargetValue (param ("triode") / 10);
    pentode.setTargetValue (param ("pentode") / 10);
    tape.setTargetValue (param ("tape") / 10);
    cut.setTargetValue (param ("lowCutFreq"));

    const int latency = osLatency + (param ("linPhase") > 0.5f ? hmps::firDelay : 0);
    if (wantedLatency.exchange (latency) != latency) triggerAsyncUpdate();

    const int source = (int) param ("testSource");
    if (source != lastSource) { test.reset(); lastSource = source; }

    for (int start = 0; start < buffer.getNumSamples(); start += maxChunk)
        processChunk (buffer, start, juce::jmin (maxChunk, buffer.getNumSamples() - start));
}

void HmpsProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int num)
{
    const int chans = juce::jmin (2, buffer.getNumChannels());
    const double sr = getSampleRate();

    const float f = cut.skip (num);
    for (int c = 0; c < chans; ++c) { hp1[c].firstOrderHigh (sr, f); hp2[c].pass (sr, f, 1.0, true); }

    // test source, input drive, 18 dB/oct low cut
    for (int i = 0; i < num; ++i)
    {
        const float src = lastSource == 1 ? test.sine() : lastSource == 2 ? test.demo() : 0.0f;
        const float g = drive.getNextValue(), m = hpfMix.getNextValue();
        for (int c = 0; c < chans; ++c)
        {
            float& s = buffer.getWritePointer (c)[start + i];
            const float x = (lastSource != 0 ? src : s) * g;
            const float y = hp2[c].process (hp1[c].process (x));
            s = x + m * (y - x);
        }
    }

    // 4x oversampled harmonics. Always running, so bypass stays time aligned.
    auto block = juce::dsp::AudioBlock<float> (buffer).getSubsetChannelBlock (0, (size_t) chans)
                                                       .getSubBlock ((size_t) start, (size_t) num);
    auto up = os->processSamplesUp (block);
    const float t = triode.skip (num), p = pentode.skip (num), tp = tape.skip (num);
    for (size_t i = 0; i < up.getNumSamples(); ++i)
    {
        const float m = (i % 4 == 0) ? dspMix.getNextValue() : dspMix.getCurrentValue();
        if (m <= 0) continue;
        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            float* d = up.getChannelPointer (c);
            d[i] += m * (hmps::shape (d[i], t, p, tp) - d[i]);
        }
    }
    os->processSamplesDown (block);

    // linear phase FIR, clip guard, output, metering
    int pos = scopePos.load();
    for (int i = 0; i < num; ++i)
    {
        const float fm = firMix.getNextValue(), cm = clipMix.getNextValue(), out = power.getNextValue();
        float v[2] {}, peak = 0;
        for (int c = 0; c < chans; ++c)
        {
            const float x = buffer.getSample (c, start + i);
            const float y = fir[c].process (x);
            v[c] = x + fm * (y - x);
            peak = juce::jmax (peak, std::abs (v[c]));
        }
        const float lg = limiter.next (peak);
        for (int c = 0; c < chans; ++c)
        {
            v[c] *= (1.0f + cm * (lg - 1.0f)) * out;
            buffer.setSample (c, start + i, v[c]);
        }
        if (chans == 1) v[1] = v[0];
        meterSum[0] += v[0] * v[0];
        meterSum[1] += v[1] * v[1];
        if (++meterCount >= 512)
        {
            for (int c = 0; c < 2; ++c) { rms[c] = std::sqrt (meterSum[c] / 512.0f); meterSum[c] = 0; }
            meterCount = 0;
        }
        scope[(size_t) pos] = 0.5f * (v[0] + v[1]);
        pos = (pos + 1) % scopeSize;
    }
    scopePos = pos;
}

void HmpsProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, data);
}

void HmpsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* HmpsProcessor::createEditor() { return new HmpsEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HmpsProcessor(); }
