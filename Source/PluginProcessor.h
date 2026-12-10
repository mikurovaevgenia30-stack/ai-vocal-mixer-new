#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

class AIVocalMixerAudioProcessor final : public juce::AudioProcessor
{
public:
    AIVocalMixerAudioProcessor();
    ~AIVocalMixerAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "AI Vocal Mixer"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    void applyAutoMix();
    float getInputLevelDb() const noexcept { return inputLevelDb.load(); }
    float getPeakDb() const noexcept { return peakDb.load(); }

private:
    static APVTS::ParameterLayout createParameterLayout();
    struct ChannelState
    {
        float lowpassState = 0.0f;
        float compEnvelope = 0.0f;
        float previous = 0.0f;
        std::vector<float> delay;
        int delayWrite = 0;
    };
    std::array<ChannelState, 2> channelState;
    double currentSampleRate = 44100.0;
    std::atomic<float> inputLevelDb { -90.0f }, peakDb { -90.0f };
    std::atomic<float> measuredRms { 0.0f }, measuredPeak { 0.0f };
    std::atomic<float> measuredHighRatio { 0.0f };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIVocalMixerAudioProcessor)
};
