#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
ThereminSawAudioProcessorEditor::ThereminSawAudioProcessorEditor (ThereminSawAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), pad (p)
{
    titleLabel.setText ("Theremin / Musical Saw",
                        juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f)).boldened());
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe8eaf2));
    addAndMakeVisible (titleLabel);

    noteLabel.setText ("-", juce::dontSendNotification);
    noteLabel.setFont (juce::Font (juce::FontOptions (16.0f)));
    noteLabel.setColour (juce::Label::textColourId, juce::Colour (0xffffc857));
    noteLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (noteLabel);

    modeBox.addItemList ({ juce::String::fromUTF8 ("테레민 (Theremin)"),
                           juce::String::fromUTF8 ("톱 악기 (Musical Saw)") }, 1);
    addAndMakeVisible (modeBox);
    modeAttachment = std::make_unique<ComboBoxAttachment> (
        processorRef.apvts, "mode", modeBox);

    addAndMakeVisible (pad);

    addSlider (vibratoRateSlider,  vibratoRateLabel,  "vibratoRate",
               juce::String::fromUTF8 ("비브라토 속도"));
    addSlider (vibratoDepthSlider, vibratoDepthLabel, "vibratoDepth",
               juce::String::fromUTF8 ("비브라토 깊이"));
    addSlider (glideSlider,        glideLabel,        "glideTime",
               juce::String::fromUTF8 ("글라이드 (포르타멘토)"));
    addSlider (bowNoiseSlider,     bowNoiseLabel,     "bowNoise",
               juce::String::fromUTF8 ("활 노이즈"));
    addSlider (blendSlider,        blendLabel,        "waveBlend",
               juce::String::fromUTF8 ("배음 블렌드"));
    addSlider (reverbSlider,       reverbLabel,       "reverbMix",
               juce::String::fromUTF8 ("리버브"));
    addSlider (octaveSlider,       octaveLabel,       "octaveShift",
               juce::String::fromUTF8 ("옥타브 이동"));
    addSlider (volumeSlider,       volumeLabel,       "masterVolume",
               juce::String::fromUTF8 ("마스터 볼륨"));

    vibratoRateAttachment  = std::make_unique<SliderAttachment> (
        processorRef.apvts, "vibratoRate", vibratoRateSlider);
    vibratoDepthAttachment = std::make_unique<SliderAttachment> (
        processorRef.apvts, "vibratoDepth", vibratoDepthSlider);
    glideAttachment        = std::make_unique<SliderAttachment> (
        processorRef.apvts, "glideTime", glideSlider);
    bowNoiseAttachment     = std::make_unique<SliderAttachment> (
        processorRef.apvts, "bowNoise", bowNoiseSlider);
    blendAttachment        = std::make_unique<SliderAttachment> (
        processorRef.apvts, "waveBlend", blendSlider);
    reverbAttachment       = std::make_unique<SliderAttachment> (
        processorRef.apvts, "reverbMix", reverbSlider);
    octaveAttachment       = std::make_unique<SliderAttachment> (
        processorRef.apvts, "octaveShift", octaveSlider);
    volumeAttachment       = std::make_unique<SliderAttachment> (
        processorRef.apvts, "masterVolume", volumeSlider);

    setResizable (true, true);
    setResizeLimits (560, 460, 1400, 1000);
    setSize (760, 560);

    startTimerHz (30);
}

ThereminSawAudioProcessorEditor::~ThereminSawAudioProcessorEditor()
{
    processorRef.setPadState (false, 69.0f, 0.0f);
}

//==============================================================================
void ThereminSawAudioProcessorEditor::addSlider (juce::Slider& slider, juce::Label& label,
                                                 const juce::String&,
                                                 const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
    slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffffc857));
    slider.setColour (juce::Slider::trackColourId, juce::Colour (0xff4a5170));
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setFont (juce::Font (juce::FontOptions (13.0f)));
    label.setColour (juce::Label::textColourId, juce::Colour (0xffaab0c4));
    addAndMakeVisible (label);
}

//==============================================================================
void ThereminSawAudioProcessorEditor::timerCallback()
{
    if (processorRef.isSounding())
    {
        const float midi = processorRef.getCurrentMidiNote();
        const int nearest = juce::roundToInt (midi);
        const int cents = juce::roundToInt ((midi - static_cast<float> (nearest)) * 100.0f);
        const double freq = 440.0 * std::pow (2.0, (static_cast<double> (midi) - 69.0) / 12.0);
        noteLabel.setText (juce::MidiMessage::getMidiNoteName (nearest, true, true, 4)
                               + (cents >= 0 ? " +" : " ") + juce::String (cents)
                               + juce::String::fromUTF8 (" cents · ")
                               + juce::String (freq, 1) + " Hz",
                           juce::dontSendNotification);
    }
    else
    {
        noteLabel.setText ("-", juce::dontSendNotification);
    }
}

//==============================================================================
void ThereminSawAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1e2a));
}

void ThereminSawAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced (14);

    auto header = bounds.removeFromTop (34);
    titleLabel.setBounds (header.removeFromLeft (300));
    noteLabel.setBounds (header.removeFromRight (230));
    modeBox.setBounds (header.reduced (6, 3));

    bounds.removeFromTop (8);
    pad.setBounds (bounds.removeFromTop (juce::jmax (150, bounds.getHeight() / 2)));

    bounds.removeFromTop (10);

    // Two columns of sliders
    auto left = bounds.removeFromLeft (bounds.getWidth() / 2 - 8);
    bounds.removeFromLeft (16);
    auto right = bounds;

    auto layoutColumn = [] (juce::Rectangle<int> area,
                            std::initializer_list<std::pair<juce::Label*, juce::Slider*>> rows)
    {
        const int rowHeight = juce::jmax (34, area.getHeight() / static_cast<int> (rows.size()));
        for (auto& row : rows)
        {
            auto r = area.removeFromTop (rowHeight);
            row.first->setBounds (r.removeFromTop (16));
            row.second->setBounds (r);
        }
    };

    layoutColumn (left,  { { &vibratoRateLabel,  &vibratoRateSlider },
                           { &vibratoDepthLabel, &vibratoDepthSlider },
                           { &glideLabel,        &glideSlider },
                           { &bowNoiseLabel,     &bowNoiseSlider } });
    layoutColumn (right, { { &blendLabel,  &blendSlider },
                           { &reverbLabel, &reverbSlider },
                           { &octaveLabel, &octaveSlider },
                           { &volumeLabel, &volumeSlider } });
}
