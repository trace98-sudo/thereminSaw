#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/** XY performance pad: X = pitch (C3..C6), Y = volume (top = loud).
    Drag with the mouse (or touch) to play; release to stop. */
class XYPad : public juce::Component
{
public:
    explicit XYPad (ThereminSawAudioProcessor& p) : processor (p)
    {
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff14161f));
        g.fillRoundedRectangle (bounds, 8.0f);

        // Semitone grid, brighter on C notes
        for (int note = minNote; note <= maxNote; ++note)
        {
            const float x = noteToX (static_cast<float> (note));
            const bool isC = (note % 12 == 0);
            const bool isBlack = juce::MidiMessage::isMidiNoteBlack (note);
            g.setColour (isC ? juce::Colour (0x55ffffff)
                             : juce::Colour (isBlack ? 0x18ffffff : 0x2cffffff));
            g.drawVerticalLine (juce::roundToInt (x), bounds.getY(), bounds.getBottom());
            if (isC)
            {
                g.setColour (juce::Colour (0xff8a90a6));
                g.setFont (11.0f);
                g.drawText ("C" + juce::String (note / 12 - 1),
                            juce::roundToInt (x) + 3, juce::roundToInt (bounds.getBottom()) - 16,
                            30, 14, juce::Justification::left);
            }
        }

        // Volume guide lines
        g.setColour (juce::Colour (0x22ffffff));
        for (int i = 1; i < 4; ++i)
        {
            const float y = bounds.getY() + bounds.getHeight() * static_cast<float> (i) / 4.0f;
            g.drawHorizontalLine (juce::roundToInt (y), bounds.getX(), bounds.getRight());
        }

        if (dragging)
        {
            g.setColour (juce::Colour (0xffffc857));
            g.drawEllipse (dragPos.x - 11.0f, dragPos.y - 11.0f, 22.0f, 22.0f, 2.0f);
            g.fillEllipse (dragPos.x - 3.0f, dragPos.y - 3.0f, 6.0f, 6.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xff8a90a6));
            g.setFont (14.0f);
            g.drawText (juce::String::fromUTF8 ("드래그해서 연주하세요  (가로: 음높이 · 세로: 볼륨)"),
                        bounds, juce::Justification::centred);
        }

        g.setColour (juce::Colour (0xff3a3f55));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override { updateFromMouse (e, true); }
    void mouseDrag (const juce::MouseEvent& e) override { updateFromMouse (e, true); }
    void mouseUp   (const juce::MouseEvent&) override
    {
        dragging = false;
        processor.setPadState (false, currentNote, 0.0f);
        repaint();
    }

private:
    static constexpr int minNote = 48; // C3
    static constexpr int maxNote = 84; // C6

    float noteToX (float note) const
    {
        const float proportion = (note - static_cast<float> (minNote))
                               / static_cast<float> (maxNote - minNote);
        return getLocalBounds().toFloat().getX()
             + proportion * getLocalBounds().toFloat().getWidth();
    }

    void updateFromMouse (const juce::MouseEvent& e, bool active)
    {
        auto bounds = getLocalBounds().toFloat();
        dragPos = e.position;
        dragging = active;

        const float xProp = juce::jlimit (0.0f, 1.0f,
            (e.position.x - bounds.getX()) / juce::jmax (1.0f, bounds.getWidth()));
        const float yProp = juce::jlimit (0.0f, 1.0f,
            (e.position.y - bounds.getY()) / juce::jmax (1.0f, bounds.getHeight()));

        currentNote = static_cast<float> (minNote)
                    + xProp * static_cast<float> (maxNote - minNote);
        const float velocity = 1.0f - yProp; // top = loud

        processor.setPadState (active, currentNote, velocity);
        repaint();
    }

    ThereminSawAudioProcessor& processor;
    bool dragging = false;
    juce::Point<float> dragPos;
    float currentNote = 69.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XYPad)
};

//==============================================================================
class ThereminSawAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit ThereminSawAudioProcessorEditor (ThereminSawAudioProcessor&);
    ~ThereminSawAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void addSlider (juce::Slider& slider, juce::Label& label,
                    const juce::String& paramID, const juce::String& text);

    ThereminSawAudioProcessor& processorRef;

    XYPad pad;
    juce::Label titleLabel, noteLabel;
    juce::ComboBox modeBox;

    juce::Slider vibratoRateSlider, vibratoDepthSlider, glideSlider,
                 bowNoiseSlider, blendSlider, reverbSlider,
                 volumeSlider, octaveSlider;
    juce::Label vibratoRateLabel, vibratoDepthLabel, glideLabel,
                bowNoiseLabel, blendLabel, reverbLabel,
                volumeLabel, octaveLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> modeAttachment;
    std::unique_ptr<SliderAttachment> vibratoRateAttachment, vibratoDepthAttachment,
        glideAttachment, bowNoiseAttachment, blendAttachment, reverbAttachment,
        volumeAttachment, octaveAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThereminSawAudioProcessorEditor)
};
