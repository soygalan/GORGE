#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include "Model.h"
#include "DSP/SynthEngine.h"
#include "DSP/Arpeggiator.h"
#include "DSP/Effects.h"

class GorgeAudioProcessor : public juce::AudioProcessor
{
public:
    GorgeAudioProcessor();
    ~GorgeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Carga un preset aunque sea el mismo que ya está elegido (botones de la interfaz)
    void loadPreset (int index);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // Controles de performance de la interfaz (no automatizables)
    std::atomic<float> uiBend { 0.0f }, uiMod { 0.0f };
    std::atomic<bool>  uiHold { false };
    // Lo que se muestra en las ruedas (interfaz + MIDI entrante)
    std::atomic<float> shownBend { 0.0f }, shownMod { 0.0f };
    std::atomic<int>   activeVoices { 0 };
    std::atomic<bool>  panic { false };

private:
    std::atomic<float>* param (const char* id) const { return apvts.getRawParameterValue (id); }
    void readParams();
    void handleMidi (const juce::MidiMessage& m, int time, bool arpActive);

    const gorge::ModelInfo& model;
    gorge::SynthEngine engine;
    gorge::Arpeggiator arp;
    gorge::Chorus chorus;
    gorge::PingPongDelay delay;
    juce::Reverb reverb;

    std::vector<float> mono, scratchR;
    std::vector<gorge::ArpEvent> arpEvents;
    std::array<int, 128> noteMap {};

    int currentProgram = 0;
    bool arpWasOn = false, midiSustain = false, lastSustain = false;
    float midiBend = 0.0f, midiMod = 0.0f;
    juce::SmoothedValue<float> outGain;

    // punteros a parámetros
    std::atomic<float> *osc1Wave, *osc2Wave, *osc2Semi, *osc2Fine, *oscMix, *subLevel, *pulseWidth, *fmAmount, *fmEnv,
                       *hpCutoff, *lpCutoff, *resonance, *filterEnv, *keyTrack, *drive, *lpSlope,
                       *fAttack, *fDecay, *fSustain, *fRelease, *aAttack, *aDecay, *aSustain, *aRelease,
                       *lfoWave, *lfoRate, *lfoPitch, *lfoFilter, *lfoPwm,
                       *voiceMode, *glide, *bendRange,
                       *chorusMix, *delayMix, *delayTime, *delayFeedback, *reverbMix,
                       *velSens, *volume,
                       *arpOn, *arpMode, *arpRate, *arpOctaves, *arpGate, *arpLatch,
                       *octave;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GorgeAudioProcessor)
};
