#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }
    float gainToDb(float gain) { return gain > 1.0e-8f ? 20.0f * std::log10(gain) : -90.0f; }
    float clamp01(float x) { return juce::jlimit(0.0f, 1.0f, x); }
}

AIVocalMixerAudioProcessor::AIVocalMixerAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

AIVocalMixerAudioProcessor::APVTS::ParameterLayout AIVocalMixerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p](const char* id, const char* name, float lo, float hi, float def, float step = 0.0f)
    {
        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float>(lo, hi, step), def));
    };
    add("input", "Input", -18.0f, 18.0f, 0.0f);
    add("lowcut", "Low Cut", 40.0f, 180.0f, 85.0f);
    add("presence", "Presence", -6.0f, 8.0f, 2.0f);
    add("comp", "Compression", 0.0f, 1.0f, 0.45f);
    add("deess", "De-Esser", 0.0f, 1.0f, 0.30f);
    add("saturation", "Saturation", 0.0f, 1.0f, 0.12f);
    add("reverb", "Reverb", 0.0f, 1.0f, 0.12f);
    add("delay", "Delay", 0.0f, 1.0f, 0.0f);
    add("mix", "Wet", 0.0f, 1.0f, 1.0f);
    add("output", "Output", -18.0f, 6.0f, -1.0f);
    return { p.begin(), p.end() };
}

void AIVocalMixerAudioProcessor::prepareToPlay(double sr, int)
{
    currentSampleRate = sr;
    const int delaySize = juce::jmax(1, (int) std::ceil(sr * 1.5));
    for (auto& ch : channelState)
    {
        ch.lowpassState = 0.0f;
        ch.compEnvelope = 0.0f;
        ch.previous = 0.0f;
        ch.delay.assign((size_t) delaySize, 0.0f);
        ch.delayWrite = 0;
    }
}

void AIVocalMixerAudioProcessor::applyAutoMix()
{
    const float rms = measuredRms.load();
    const float peak = measuredPeak.load();
    const float high = measuredHighRatio.load();

    // Heuristic parameter suggestion from the live input analysis.
    // This is signal analysis, not a trained neural-network inference model.
    const float rmsDb = gainToDb(rms);
    const float crestDb = gainToDb(peak) - rmsDb;
    const float inputTrim = juce::jlimit(-6.0f, 8.0f, -18.0f - rmsDb);
    const float compAmount = juce::jlimit(0.25f, 0.82f, 0.42f + (crestDb - 8.0f) * 0.035f);
    const float deessAmount = juce::jlimit(0.15f, 0.75f, 0.22f + high * 1.5f);

    parameters.getParameter("input")->setValueNotifyingHost(
        parameters.getParameter("input")->convertTo0to1(inputTrim));
    parameters.getParameter("lowcut")->setValueNotifyingHost(
        parameters.getParameter("lowcut")->convertTo0to1(85.0f));
    parameters.getParameter("presence")->setValueNotifyingHost(
        parameters.getParameter("presence")->convertTo0to1(high > 0.22f ? 1.0f : 2.8f));
    parameters.getParameter("comp")->setValueNotifyingHost(
        parameters.getParameter("comp")->convertTo0to1(compAmount));
    parameters.getParameter("deess")->setValueNotifyingHost(
        parameters.getParameter("deess")->convertTo0to1(deessAmount));
    parameters.getParameter("saturation")->setValueNotifyingHost(
        parameters.getParameter("saturation")->convertTo0to1(0.10f));
    parameters.getParameter("reverb")->setValueNotifyingHost(
        parameters.getParameter("reverb")->convertTo0to1(0.10f));
    parameters.getParameter("delay")->setValueNotifyingHost(
        parameters.getParameter("delay")->convertTo0to1(0.0f));
    parameters.getParameter("mix")->setValueNotifyingHost(
        parameters.getParameter("mix")->convertTo0to1(1.0f));
    parameters.getParameter("output")->setValueNotifyingHost(
        parameters.getParameter("output")->convertTo0to1(-1.0f));
}

void AIVocalMixerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    for (int c = inputChannels; c < outputChannels; ++c)
        buffer.clear(c, 0, n);

    const float inputGain = dbToGain(parameters.getRawParameterValue("input")->load());
    const float lowCut = parameters.getRawParameterValue("lowcut")->load();
    const float presence = parameters.getRawParameterValue("presence")->load();
    const float comp = parameters.getRawParameterValue("comp")->load();
    const float deess = parameters.getRawParameterValue("deess")->load();
    const float saturation = parameters.getRawParameterValue("saturation")->load();
    const float reverb = parameters.getRawParameterValue("reverb")->load();
    const float delay = parameters.getRawParameterValue("delay")->load();
    const float wet = parameters.getRawParameterValue("mix")->load();
    const float outputGain = dbToGain(parameters.getRawParameterValue("output")->load());

    double sumSq = 0.0;
    float blockPeak = 0.0f, highSum = 0.0f, signalSum = 0.0f;
    const float hpCoeff = std::exp(-2.0f * juce::MathConstants<float>::pi * lowCut / (float) currentSampleRate);
    const float envAttack = std::exp(-1.0f / (0.010f * (float) currentSampleRate));
    const float envRelease = std::exp(-1.0f / (0.100f * (float) currentSampleRate));
    const int channelsToProcess = juce::jmin(inputChannels, 2);

    for (int c = 0; c < channelsToProcess; ++c)
    {
        auto* x = buffer.getWritePointer(c);
        auto& st = channelState[(size_t)c];
        const int dSize = (int) st.delay.size();
        const int delaySamples = juce::jlimit(1, dSize - 1,
            (int) (currentSampleRate * (0.18 + 0.22 * delay)));
        const float threshold = dbToGain(-18.0f - comp * 8.0f);
        const float ratio = 1.5f + comp * 5.5f;

        for (int i = 0; i < n; ++i)
        {
            const float dry = x[i];
            const float absIn = std::abs(dry);
            sumSq += (double) dry * dry;
            blockPeak = juce::jmax(blockPeak, absIn);
            const float highPart = std::abs(dry - st.previous);
            highSum += highPart;
            signalSum += absIn;

            float s = dry * inputGain;

            // One-pole high-pass filter.
            st.lowpassState = (1.0f - hpCoeff) * s + hpCoeff * st.lowpassState;
            s -= st.lowpassState;

            // Presence: gentle nonlinear upper-mid emphasis approximation.
            const float edge = s - st.previous;
            s += edge * (presence / 8.0f) * 0.10f;

            // Envelope compressor with soft knee-like gain reduction.
            const float rectified = std::abs(s);
            const float coeff = rectified > st.compEnvelope ? envAttack : envRelease;
            st.compEnvelope = coeff * st.compEnvelope + (1.0f - coeff) * rectified;
            if (st.compEnvelope > threshold && threshold > 0.0f)
            {
                const float compressed = threshold + (st.compEnvelope - threshold) / ratio;
                s *= compressed / (st.compEnvelope + 1.0e-9f);
            }

            // High-frequency transient reduction as a lightweight de-esser approximation.
            const float highTransient = s - st.previous;
            s -= highTransient * deess * 0.10f;

            // Saturation.
            const float drive = 1.0f + saturation * 5.0f;
            s = std::tanh(s * drive) / std::tanh(drive);

            // Short feedback delay and a simple decaying ambience tap.
            float delayed = st.delay[(size_t) st.delayWrite];
            st.delay[(size_t) st.delayWrite] = s + delayed * 0.22f;
            st.delayWrite = (st.delayWrite + 1) % dSize;
            const float fx = delayed * (delay * 0.48f) + delayed * (reverb * 0.12f);

            const float processed = (s + fx) * outputGain;
            x[i] = dry * (1.0f - wet) + processed * wet;
            st.previous = s;
        }
    }

    const float rms = channelsToProcess > 0 && n > 0
        ? (float) std::sqrt(sumSq / (double)(channelsToProcess * n)) : 0.0f;
    measuredRms.store(rms);
    measuredPeak.store(blockPeak);
    measuredHighRatio.store(signalSum > 1.0e-8f ? highSum / signalSum : 0.0f);
    inputLevelDb.store(gainToDb(rms));
    peakDb.store(gainToDb(blockPeak));
}

juce::AudioProcessorEditor* AIVocalMixerAudioProcessor::createEditor()
{
    return new AIVocalMixerAudioProcessorEditor(*this);
}

void AIVocalMixerAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void AIVocalMixerAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AIVocalMixerAudioProcessor();
}
