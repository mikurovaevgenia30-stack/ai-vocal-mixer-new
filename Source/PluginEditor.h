#pragma once
#include "PluginProcessor.h"

class AIVocalMixerAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit AIVocalMixerAudioProcessorEditor(AIVocalMixerAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void setupSlider(juce::Slider&, const juce::String&, const juce::String&);
    void timerCallback() override;
    AIVocalMixerAudioProcessor& processor;
    juce::TextButton autoButton { "✦  AUTO MIX" };
    juce::Label title, subtitle, inputMeter, peakMeter, hint;
    juce::Slider input, lowcut, presence, comp, deess, saturation, reverb, delay, mix, output;
    std::vector<std::unique_ptr<juce::Label>> sliderLabels;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<Attachment>> attachments;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIVocalMixerAudioProcessorEditor)
};
