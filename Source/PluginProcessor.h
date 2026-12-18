#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <vector>

//==============================================================================
/**
    ThereminSaw - a monophonic theremin / musical-saw synthesiser.

    Two instrument modes:
      - Theremin: sine + soft harmonics through a low-pass filter,
                  smooth exponential glide (portamento).
      - Musical saw: sine + faint harmonics + bow noise, with an elastic
                  spring-like pitch bend, like bending a saw blade.

    Played either from MIDI (notes + pitch bend for glissando, legato) or
    from the XY pad in the editor (X = pitch, Y = volume).
*/
class ThereminSawAudioProcessor : public juce::AudioProcessor
{
public:
    ThereminSawAudioProcessor();
    ~ThereminSawAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==========================================================================
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==========================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;

    /** Called from the editor's XY pad (message thread).
        midiNote is a fractional MIDI note number, velocity is 0..1. */
    void setPadState (bool active, float midiNote, float velocity)
    {
        padMidiNote.store (midiNote);
        padVelocity.store (juce::jlimit (0.0f, 1.0f, velocity));
        padActive.store (active);
    }

    /** Current sounding pitch (fractional MIDI note), for the editor display. */
    float getCurrentMidiNote() const { return displayMidiNote.load(); }
    bool  isSounding() const        { return displayAmp.load() > 0.001f; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void handleMidiMessage (const juce::MidiMessage& message);
    float nextRandomSample();

    // --- voice state (audio thread only, except the pad atomics) ---
    double sampleRate = 44100.0;
    std::vector<int> heldNotes;          // MIDI notes currently held (last = newest)
    float pitchBendSemitones = 0.0f;     // +/- 12 semitones
    float midiVelocity = 0.8f;

    float currentMidi = 69.0f;           // smoothed pitch (fractional MIDI note)
    float midiSpringVelocity = 0.0f;     // for the saw's elastic bend
    float amp = 0.0f;                    // smoothed amplitude envelope
    double phase = 0.0;                  // oscillator phase in cycles
    double vibratoPhase = 0.0;
    float vibratoAmount = 0.0f;          // ramps in while a note is held
    float lowpassState = 0.0f;
    float noiseLpState = 0.0f;
    float noiseHpState = 0.0f;
    juce::Random random;

    // --- editor XY pad (written on message thread, read on audio thread) ---
    std::atomic<bool>  padActive   { false };
    std::atomic<float> padMidiNote { 69.0f };
    std::atomic<float> padVelocity { 0.0f };

    std::atomic<float> displayMidiNote { 69.0f };
    std::atomic<float> displayAmp      { 0.0f };

    juce::dsp::Reverb reverb;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThereminSawAudioProcessor)
};
