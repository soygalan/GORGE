#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"

GorgeAudioProcessor::GorgeAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GORGE", gorge::createParameterLayout()),
      model (gorge::getModel())
{
    osc1Wave = param ("osc1Wave");   osc2Wave = param ("osc2Wave");   osc2Semi = param ("osc2Semi");
    osc2Fine = param ("osc2Fine");   oscMix = param ("oscMix");       subLevel = param ("subLevel");
    pulseWidth = param ("pulseWidth"); fmAmount = param ("fmAmount"); fmEnv = param ("fmEnv");
    hpCutoff = param ("hpCutoff");   lpCutoff = param ("lpCutoff");   resonance = param ("resonance");
    filterEnv = param ("filterEnv"); keyTrack = param ("keyTrack");   drive = param ("drive");
    lpSlope = param ("lpSlope");
    fAttack = param ("fAttack");     fDecay = param ("fDecay");       fSustain = param ("fSustain");
    fRelease = param ("fRelease");   aAttack = param ("aAttack");     aDecay = param ("aDecay");
    aSustain = param ("aSustain");   aRelease = param ("aRelease");
    lfoWave = param ("lfoWave");     lfoRate = param ("lfoRate");     lfoPitch = param ("lfoPitch");
    lfoFilter = param ("lfoFilter"); lfoPwm = param ("lfoPwm");
    voiceMode = param ("voiceMode"); glide = param ("glide");         bendRange = param ("bendRange");
    chorusMix = param ("chorus");    delayMix = param ("delayMix");   delayTime = param ("delayTime");
    delayFeedback = param ("delayFeedback"); reverbMix = param ("reverb");
    velSens = param ("velSens");     volume = param ("volume");
    arpOn = param ("arpOn");         arpMode = param ("arpMode");     arpRate = param ("arpRate");
    arpOctaves = param ("arpOctaves"); arpGate = param ("arpGate");   arpLatch = param ("arpLatch");
    octave = param ("octave");

    engine.setModel (model.maxVoices, model.analog, model.nonlinearFilter);
    noteMap.fill (-1);
    loadPreset (0);
}

// ============================================================================ presets
int GorgeAudioProcessor::getNumPrograms()            { return juce::jmax (1, (int) model.presets.size()); }
int GorgeAudioProcessor::getCurrentProgram()         { return currentProgram; }

const juce::String GorgeAudioProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) model.presets.size()))
        return model.presets[(size_t) index].name;
    return {};
}

void GorgeAudioProcessor::setCurrentProgram (int index)
{
    // Algunos hosts reenvían el programa actual al cargar un proyecto:
    // si es el mismo no pisamos los ajustes que hizo el usuario.
    if (index == currentProgram)
        return;
    loadPreset (index);
}

void GorgeAudioProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) model.presets.size()))
        return;

    currentProgram = index;
    const auto& preset = model.presets[(size_t) index];

    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID() != "octave")
                rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : preset.values)
    {
        auto* rp = apvts.getParameter (id);
        jassert (rp != nullptr); // id de preset mal escrito
        if (rp != nullptr)
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    }

    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

// ============================================================================ estado
void GorgeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void GorgeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
        }
    }
}

// ============================================================================ audio
bool GorgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void GorgeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int block = juce::jmax (samplesPerBlock, 32);
    mono.assign ((size_t) block, 0.0f);
    scratchR.assign ((size_t) block, 0.0f);
    arpEvents.clear();
    arpEvents.reserve (256);

    engine.prepare (sampleRate, block);
    arp.prepare (sampleRate);
    chorus.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.setSampleRate (sampleRate);
    reverb.reset();

    outGain.reset (sampleRate, 0.03);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (volume->load()));

    noteMap.fill (-1);
    keyboardState.reset();
    arpWasOn = false;
    lastSustain = false;
}

void GorgeAudioProcessor::readParams()
{
    gorge::EngineParams p;
    p.wave1 = (int) osc1Wave->load();
    p.wave2 = (int) osc2Wave->load();
    p.osc2Semis = osc2Semi->load() + osc2Fine->load() / 100.0f;
    p.oscMix = oscMix->load();
    p.subLevel = subLevel->load();
    p.pulseWidth = pulseWidth->load();
    p.fmAmount = fmAmount->load();
    p.fmEnv = fmEnv->load();
    p.hpHz = hpCutoff->load();
    p.lpHz = lpCutoff->load();
    p.resonance = resonance->load();
    p.filterEnv = filterEnv->load();
    p.keyTrack = keyTrack->load();
    p.drive = drive->load();
    p.slope24 = lpSlope->load() > 0.5f;
    p.fA = fAttack->load(); p.fD = fDecay->load(); p.fS = fSustain->load(); p.fR = fRelease->load();
    p.aA = aAttack->load(); p.aD = aDecay->load(); p.aS = aSustain->load(); p.aR = aRelease->load();
    p.lfoWave = (int) lfoWave->load();
    p.lfoRate = lfoRate->load();
    p.lfoPitch = lfoPitch->load();
    p.lfoFilter = lfoFilter->load();
    p.lfoPwm = lfoPwm->load();
    p.voiceMode = (int) voiceMode->load();
    p.glide = glide->load();
    p.bendRange = bendRange->load();
    p.velSens = velSens->load();
    engine.setParams (p);
}

void GorgeAudioProcessor::handleMidi (const juce::MidiMessage& m, int time, bool arpActive)
{
    if (m.isNoteOn())
    {
        const int in = m.getNoteNumber();
        const int shifted = juce::jlimit (0, 127, in + 12 * (int) octave->load());
        noteMap[(size_t) in] = shifted;
        const float vel = m.getFloatVelocity();
        if (arpActive) arp.noteOn (shifted, vel, time, arpEvents);
        else           engine.noteOn (shifted, vel);
    }
    else if (m.isNoteOff())
    {
        const int in = m.getNoteNumber();
        int shifted = noteMap[(size_t) in];
        if (shifted < 0) shifted = juce::jlimit (0, 127, in + 12 * (int) octave->load());
        noteMap[(size_t) in] = -1;
        if (arpActive) arp.noteOff (shifted, time, arpEvents);
        else           engine.noteOff (shifted);
    }
    else if (m.isSustainPedalOn())  midiSustain = true;
    else if (m.isSustainPedalOff()) midiSustain = false;
    else if (m.isPitchWheel())      midiBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isController() && m.getControllerNumber() == 1)
        midiMod = (float) m.getControllerValue() / 127.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        engine.allNotesOff (m.isAllSoundOff());
        arp.stop (time, arpEvents);
        arp.reset();
        noteMap.fill (-1);
    }

    // sustain: pedal MIDI o botón HOLD. Con el arpegiador funciona como latch.
    const bool sus = midiSustain || uiHold.load();
    if (sus != lastSustain)
    {
        lastSustain = sus;
        if (! arpActive) engine.setSustain (sus);
    }
}

void GorgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n <= 0) return;
    if ((size_t) n > mono.size()) { mono.resize ((size_t) n); scratchR.resize ((size_t) n); }

    // teclado en pantalla -> MIDI
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    readParams();

    if (panic.exchange (false))
    {
        engine.allNotesOff (true);
        arp.reset();
        noteMap.fill (-1);
        midiSustain = false;
        engine.setSustain (false);
        lastSustain = false;
        delay.clear();
        reverb.reset();
    }

    // transporte del host
    double bpm = 120.0, ppq = 0.0;
    bool playing = false, ppqValid = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) { ppq = *q; ppqValid = true; }
        }
    }

    // arpegiador
    arpEvents.clear();
    const bool arpActive = arpOn->load() > 0.5f;
    if (arpActive != arpWasOn)
    {
        engine.allNotesOff (false);
        arp.stop (0, arpEvents);
        arp.reset();
        arpEvents.clear();
        noteMap.fill (-1);
        engine.setSustain (false);
        lastSustain = false;
        arpWasOn = arpActive;
    }
    const bool sustainNow = midiSustain || uiHold.load();
    arp.setParams ((int) arpMode->load(), gorge::arpRateToBeats ((int) arpRate->load()),
                   (int) arpOctaves->load(), arpGate->load(), arpLatch->load() > 0.5f || sustainNow);
    if (arpActive)
        arp.beginBlock (bpm, playing, ppq, ppqValid, arpEvents);

    if (! arpActive && sustainNow != lastSustain)
    {
        lastSustain = sustainNow;
        engine.setSustain (sustainNow);
    }

    // eventos + render del motor, con precisión de muestra
    std::fill (mono.begin(), mono.begin() + n, 0.0f);
    float* out = mono.data();
    size_t arpRead = 0;

    auto flushArp = [&] (int upTo, int& cursor)
    {
        while (arpRead < arpEvents.size())
        {
            const auto e = arpEvents[arpRead];
            const int t = juce::jlimit (cursor, upTo, e.time);
            if (e.time > upTo) break;
            engine.render (out + cursor, t - cursor);
            cursor = t;
            if (e.on) engine.noteOn (e.note, e.velocity);
            else      engine.noteOff (e.note);
            ++arpRead;
        }
    };

    auto runSegment = [&] (int start, int end)
    {
        int cursor = start;
        if (arpActive)
        {
            arp.advance (start, end - start, arpEvents);
            flushArp (end, cursor);
        }
        engine.render (out + cursor, end - cursor);
    };

    engine.setBend (juce::jlimit (-1.0f, 1.0f, midiBend + uiBend.load()));
    engine.setMod (juce::jmax (midiMod, uiMod.load()));

    int cursor = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (0, n, meta.samplePosition);
        if (t > cursor) { runSegment (cursor, t); cursor = t; }
        else if (arpActive) { int c = cursor; flushArp (cursor, c); }
        handleMidi (meta.getMessage(), cursor, arpActive);
        engine.setBend (juce::jlimit (-1.0f, 1.0f, midiBend + uiBend.load()));
        engine.setMod (juce::jmax (midiMod, uiMod.load()));
    }
    if (cursor < n) runSegment (cursor, n);
    if (arpActive) { int c = n; flushArp (n, c); }

    shownBend = juce::jlimit (-1.0f, 1.0f, midiBend + uiBend.load());
    shownMod  = juce::jmax (midiMod, uiMod.load());
    activeVoices = engine.countActiveVoices();

    // efectos (estéreo)
    const int numCh = buffer.getNumChannels();
    float* L = buffer.getWritePointer (0);
    // en mono usamos un buffer temporal para el canal derecho
    float* R = numCh > 1 ? buffer.getWritePointer (1) : scratchR.data();

    chorus.process (out, L, R, n, chorusMix->load());
    delay.process (L, R, n, delayMix->load(), delayTime->load(), delayFeedback->load());

    const float rev = reverbMix->load();
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.82f;
    rp.damping = 0.45f;
    rp.width = 1.0f;
    rp.wetLevel = rev * 0.35f;
    rp.dryLevel = 0.5f; // la reverb de JUCE multiplica el seco por 2
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (L, R, n);

    outGain.setTargetValue (juce::Decibels::decibelsToGain (volume->load()));
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        L[i] = gorge::softClip (L[i] * g);
        R[i] = gorge::softClip (R[i] * g);
    }

    if (numCh == 1)
        for (int i = 0; i < n; ++i)
            L[i] = 0.5f * (L[i] + R[i]);

    for (int ch = 2; ch < numCh; ++ch)
        buffer.clear (ch, 0, n);
}

juce::AudioProcessorEditor* GorgeAudioProcessor::createEditor()
{
    return new GorgeAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GorgeAudioProcessor();
}
