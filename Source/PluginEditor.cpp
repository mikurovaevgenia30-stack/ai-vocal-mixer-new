#include "PluginEditor.h"

AIVocalMixerAudioProcessorEditor::AIVocalMixerAudioProcessorEditor(AIVocalMixerAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(760, 520);
    title.setText("AI VOCAL MIXER", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff5f0ff));
    addAndMakeVisible(title);

    subtitle.setText("VOCAL INTELLIGENCE  /  WINDOWS VST3", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.5f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffa99dbd));
    addAndMakeVisible(subtitle);

    autoButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff8050df));
    autoButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff986cf0));
    autoButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    autoButton.setFont(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)));
    autoButton.onClick = [this] { processor.applyAutoMix(); };
    addAndMakeVisible(autoButton);

    inputMeter.setColour(juce::Label::textColourId, juce::Colour(0xffcfc2e4));
    peakMeter.setColour(juce::Label::textColourId, juce::Colour(0xffcfc2e4));
    hint.setText("Play or record vocal, then press AUTO MIX to analyse the incoming signal.", juce::dontSendNotification);
    hint.setColour(juce::Label::textColourId, juce::Colour(0xffa99dbd));
    hint.setFont(juce::Font(juce::FontOptions(10.0f)));
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(peakMeter);
    addAndMakeVisible(hint);

    setupSlider(input, "input", "INPUT");
    setupSlider(lowcut, "lowcut", "LOW CUT");
    setupSlider(presence, "presence", "PRESENCE");
    setupSlider(comp, "comp", "COMP");
    setupSlider(deess, "deess", "DE-ESSER");
    setupSlider(saturation, "saturation", "SATURATION");
    setupSlider(reverb, "reverb", "REVERB");
    setupSlider(delay, "delay", "DELAY");
    setupSlider(mix, "mix", "DRY / WET");
    setupSlider(output, "output", "OUTPUT");
    startTimerHz(8);
}

void AIVocalMixerAudioProcessorEditor::setupSlider(juce::Slider& s, const juce::String& id, const juce::String& name)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 17);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffa875ff));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff1eaff));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff51465f));
    addAndMakeVisible(s);

    auto label = std::make_unique<juce::Label>();
    label->setText(name, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    label->setColour(juce::Label::textColourId, juce::Colour(0xffcfc5dc));
    addAndMakeVisible(*label);
    sliderLabels.push_back(std::move(label));
    attachments.push_back(std::make_unique<Attachment>(processor.parameters, id, s));
}

void AIVocalMixerAudioProcessorEditor::timerCallback()
{
    inputMeter.setText("INPUT RMS  " + juce::String(processor.getInputLevelDb(), 1) + " dB", juce::dontSendNotification);
    peakMeter.setText("PEAK  " + juce::String(processor.getPeakDb(), 1) + " dBFS", juce::dontSendNotification);
}

void AIVocalMixerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff120f19));
    auto bounds = getLocalBounds().toFloat().reduced(10.0f);
    g.setColour(juce::Colour(0xff1d1727));
    g.fillRoundedRectangle(bounds, 16.0f);
    g.setColour(juce::Colour(0xff69469d));
    g.drawRoundedRectangle(bounds, 16.0f, 1.2f);
    g.setColour(juce::Colour(0xff332641));
    g.drawLine(28.0f, 92.0f, 732.0f, 92.0f, 1.0f);
    g.setColour(juce::Colour(0xff251d30));
    for (int row = 0; row < 2; ++row)
        for (int col = 0; col < 5; ++col)
            g.fillRoundedRectangle(24.0f + col * 143.0f, 126.0f + row * 166.0f, 132.0f, 145.0f, 10.0f);
}

void AIVocalMixerAudioProcessorEditor::resized()
{
    title.setBounds(28, 20, 330, 36);
    subtitle.setBounds(30, 57, 360, 20);
    autoButton.setBounds(550, 28, 180, 46);
    inputMeter.setBounds(28, 84, 145, 18);
    peakMeter.setBounds(180, 84, 145, 18);
    hint.setBounds(340, 84, 390, 18);

    juce::Slider* sliders[] = { &input, &lowcut, &presence, &comp, &deess,
                                &saturation, &reverb, &delay, &mix, &output };
    for (int i = 0; i < 10; ++i)
    {
        const int col = i % 5, row = i / 5;
        const int x = 34 + col * 143;
        const int y = 145 + row * 166;
        sliderLabels[(size_t)i]->setBounds(x, y - 10, 112, 20);
        sliders[i]->setBounds(x + 4, y + 12, 104, 112);
    }
}
