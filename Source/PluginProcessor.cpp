#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
namespace ParamIDs
{
    inline constexpr auto mode         = "mode";
    inline constexpr auto vibratoRate  = "vibratoRate";
    inline constexpr auto vibratoDepth = "vibratoDepth";
    inline constexpr auto glideTime    = "glideTime";
    inline constexpr auto bowNoise     = "bowNoise";
    inline constexpr auto waveBlend    = "waveBlend";
    inline constexpr auto reverbMix    = "reverbMix";
    inline constexpr auto masterVolume = "masterVolume";
    inline constexpr auto octaveShift  = "octaveShift";
}

//==============================================================================
ThereminSawAudioProcessor::ThereminSawAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

ThereminSawAudioProcessor::~ThereminSawAudioProcessor() = default;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
ThereminSawAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::mode, 1 }, "Mode",
        StringArray { "Theremin", "Musical Saw" }, 0));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::vibratoRate, 1 }, "Vibrato Rate",
        NormalisableRange<float> (0.1f, 10.0f, 0.01f), 5.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::vibratoDepth, 1 }, "Vibrato Depth",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 18.0f,
        AudioParameterFloatAttributes().withLabel ("cents")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::glideTime, 1 }, "Glide Time",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.08f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::bowNoise, 1 }, "Bow Noise",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.25f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::waveBlend, 1 }, "Harmonic Blend",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::reverbMix, 1 }, "Reverb Mix",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::masterVolume, 1 }, "Master Volume",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.8f));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { ParamIDs::octaveShift, 1 }, "Octave Shift", -2, 2, 0));

    return layout;
}

//==============================================================================
const juce::String ThereminSawAudioProcessor::getName() const { return JucePlugin_Name; }
bool ThereminSawAudioProcessor::acceptsMidi() const  { return true; }
bool ThereminSawAudioProcessor::producesMidi() const { return false; }
bool ThereminSawAudioProcessor::isMidiEffect() const { return false; }
double ThereminSawAudioProcessor::getTailLengthSeconds() const { return 2.0; }

int ThereminSawAudioProcessor::getNumPrograms() { return 1; }
int ThereminSawAudioProcessor::getCurrentProgram() { return 0; }
void ThereminSawAudioProcessor::setCurrentProgram (int) {}
const juce::String ThereminSawAudioProcessor::getProgramName (int) { return {}; }
void ThereminSawAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void ThereminSawAudioProcessor::prepareToPlay (double newSampleRate, int samplesPerBlock)
{
    sampleRate = newSampleRate;
    heldNotes.clear();
    pitchBendSemitones = 0.0f;
    amp = 0.0f;
    vibratoAmount = 0.0f;
    midiSpringVelocity = 0.0f;
    lowpassState = 0.0f;
    noiseLpState = 0.0f;
    noiseHpState = 0.0f;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (juce::jmax (1, samplesPerBlock));
    spec.numChannels = 2;
    reverb.prepare (spec);
    reverb.reset();
}

void ThereminSawAudioProcessor::releaseResources() {}

bool ThereminSawAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono()
        || out == juce::AudioChannelSet::stereo();
}

//==============================================================================
void ThereminSawAudioProcessor::handleMidiMessage (const juce::MidiMessage& message)
{
    if (message.isNoteOn())
    {
        const int note = message.getNoteNumber();
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note),
                         heldNotes.end());
        heldNotes.push_back (note);
        midiVelocity = message.getFloatVelocity();
    }
    else if (message.isNoteOff())
    {
        const int note = message.getNoteNumber();
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note),
                         heldNotes.end());
    }
    else if (message.isPitchWheel())
    {
        // +/- 12 semitones so the pitch wheel can do full glissandi.
        pitchBendSemitones = (static_cast<float> (message.getPitchWheelValue()) - 8192.0f)
                             / 8192.0f * 12.0f;
    }
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        heldNotes.clear();
    }
}

float ThereminSawAudioProcessor::nextRandomSample()
{
    return random.nextFloat() * 2.0f - 1.0f;
}

//==============================================================================
void ThereminSawAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    for (const auto metadata : midiMessages)
        handleMidiMessage (metadata.getMessage());
    midiMessages.clear();

    // --- read parameters -----------------------------------------------------
    const bool  sawMode   = apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;
    const float vibRate   = apvts.getRawParameterValue (ParamIDs::vibratoRate)->load();
    const float vibDepth  = apvts.getRawParameterValue (ParamIDs::vibratoDepth)->load(); // cents
    const float glideTime = apvts.getRawParameterValue (ParamIDs::glideTime)->load();    // seconds
    const float bowNoise  = apvts.getRawParameterValue (ParamIDs::bowNoise)->load();
    const float blend     = apvts.getRawParameterValue (ParamIDs::waveBlend)->load();
    const float revMix    = apvts.getRawParameterValue (ParamIDs::reverbMix)->load();
    const float masterVol = apvts.getRawParameterValue (ParamIDs::masterVolume)->load();
    const float octave    = apvts.getRawParameterValue (ParamIDs::octaveShift)->load() * 12.0f;

    // --- decide target pitch / amplitude ------------------------------------
    bool  gateOn = false;
    float targetMidi = currentMidi;
    float targetAmp = 0.0f;

    if (padActive.load())
    {
        gateOn = true;
        targetMidi = padMidiNote.load() + octave;
        targetAmp = padVelocity.load();
    }
    else if (! heldNotes.empty())
    {
        gateOn = true;
        targetMidi = static_cast<float> (heldNotes.back()) + pitchBendSemitones + octave;
        targetAmp = 0.25f + 0.75f * midiVelocity;
    }

    // --- smoothing coefficients ---------------------------------------------
    const float sr = static_cast<float> (sampleRate);
    // Glide: one-pole in the (log) MIDI-note domain. The saw bends more
    // slowly and elastically, so give it a longer effective time.
    const float effectiveGlide = juce::jmax (0.001f, glideTime * (sawMode ? 2.2f : 1.0f));
    const float glideCoeff = 1.0f - std::exp (-1.0f / (effectiveGlide * sr));
    const float attackCoeff  = 1.0f - std::exp (-1.0f / ((sawMode ? 0.09f : 0.03f) * sr));
    const float releaseCoeff = 1.0f - std::exp (-1.0f / (0.18f * sr));
    const float lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi
                                           * (sawMode ? 5200.0f : 3800.0f) / sr);

    float* outL = buffer.getWritePointer (0);
    float* outR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        // Pitch movement
        if (sawMode)
        {
            // Elastic spring towards the target (blade bending).
            const float stiffness = glideCoeff * 0.55f;
            midiSpringVelocity += (targetMidi - currentMidi) * stiffness;
            midiSpringVelocity *= 0.94f; // damping
            currentMidi += midiSpringVelocity;
        }
        else
        {
            currentMidi += (targetMidi - currentMidi) * glideCoeff;
            midiSpringVelocity = 0.0f;
        }

        // Vibrato fades in while sounding
        vibratoAmount += ((gateOn ? 1.0f : 0.0f) - vibratoAmount)
                         * (1.0f - std::exp (-1.0f / (0.6f * sr)));
        vibratoPhase += static_cast<double> (vibRate) / sampleRate;
        if (vibratoPhase >= 1.0) vibratoPhase -= 1.0;
        const float vibSemitones = (vibDepth / 100.0f) * vibratoAmount
            * std::sin (2.0f * juce::MathConstants<float>::pi
                        * static_cast<float> (vibratoPhase));

        const float freq = 440.0f * std::pow (2.0f, (currentMidi + vibSemitones - 69.0f) / 12.0f);

        // Amplitude envelope
        const float coeff = targetAmp > amp ? attackCoeff : releaseCoeff;
        amp += (targetAmp - amp) * coeff;

        // Oscillator: fundamental + harmonics
        phase += static_cast<double> (freq) / sampleRate;
        if (phase >= 1.0) phase -= std::floor (phase);
        const float ph = 2.0f * juce::MathConstants<float>::pi * static_cast<float> (phase);

        float sample = std::sin (ph);
        if (sawMode)
        {
            sample += blend * (0.22f * std::sin (2.0f * ph)
                             + 0.07f * std::sin (3.0f * ph)
                             + 0.03f * std::sin (4.0f * ph));
            // Bow noise: band-passed white noise, louder while pitch moves.
            const float white = nextRandomSample();
            noiseLpState += 0.35f * (white - noiseLpState);
            noiseHpState += 0.02f * (noiseLpState - noiseHpState);
            const float bow = (noiseLpState - noiseHpState)
                              * bowNoise * (0.35f + juce::jmin (1.0f, std::abs (midiSpringVelocity) * 30.0f));
            sample += bow * 1.4f;
        }
        else
        {
            sample += blend * (0.38f * std::sin (2.0f * ph)
                             + 0.14f * std::sin (3.0f * ph)
                             + 0.05f * std::sin (4.0f * ph));
            sample += bowNoise * 0.04f * nextRandomSample(); // faint air
        }

        // Gentle low-pass to keep it mellow
        lowpassState += lpCoeff * (sample - lowpassState);
        const float out = lowpassState * amp * masterVol * 0.85f;

        outL[i] = out;
        if (outR != nullptr)
            outR[i] = out;
    }

    for (int ch = 2; ch < numChannels; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);

    // --- reverb --------------------------------------------------------------
    if (revMix > 0.001f && numChannels >= 2)
    {
        juce::dsp::Reverb::Parameters params;
        params.roomSize = 0.72f;
        params.damping = 0.45f;
        params.wetLevel = revMix * 0.55f;
        params.dryLevel = 1.0f - revMix * 0.25f;
        params.width = 0.9f;
        params.freezeMode = 0.0f;
        reverb.setParameters (params);

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        reverb.process (context);
    }

    displayMidiNote.store (currentMidi);
    displayAmp.store (amp);
}

//==============================================================================
bool ThereminSawAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* ThereminSawAudioProcessor::createEditor()
{
    return new ThereminSawAudioProcessorEditor (*this);
}

//==============================================================================
void ThereminSawAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ThereminSawAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ThereminSawAudioProcessor();
}
