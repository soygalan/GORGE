// Test offline: renderiza todos los presets, chequea que no haya NaN / saturación / silencio,
// escribe un WAV de demo y una captura PNG de la interfaz.
#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>
#include <iostream>

namespace
{
struct Stats { float peak = 0.0f; double sumSq = 0.0; long n = 0; bool bad = false; };

void accumulate (Stats& s, const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (ch, i);
            if (! std::isfinite (v)) s.bad = true;
            s.peak = std::max (s.peak, std::abs (v));
            s.sumSq += (double) v * v;
            ++s.n;
        }
}

// Renderiza "seconds" segundos, llamando a midiAt(blockStart, midiBuffer) para cada bloque
template <typename Fn>
Stats render (GorgeAudioProcessor& p, double seconds, juce::AudioBuffer<float>* record, Fn&& midiAt, int block = 512)
{
    Stats s;
    const int total = (int) (seconds * 48000.0);
    juce::AudioBuffer<float> buf (2, block);
    for (int pos = 0; pos < total; pos += block)
    {
        juce::MidiBuffer midi;
        midiAt (pos, block, midi);
        p.processBlock (buf, midi);
        accumulate (s, buf);
        if (record != nullptr)
        {
            const int start = record->getNumSamples();
            record->setSize (2, start + block, true, false, true);
            for (int ch = 0; ch < 2; ++ch)
                record->copyFrom (ch, start, buf, ch, 0, block);
        }
    }
    return s;
}

void noteEvents (juce::MidiBuffer& midi, int pos, int block, int at, std::initializer_list<int> notes, bool on)
{
    if (at >= pos && at < pos + block)
        for (int n : notes)
            midi.addEvent (on ? juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, n), at - pos);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int failures = 0;

    GorgeAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    juce::AudioBuffer<float> demo (2, 0);
    std::cout << "== GORGE " << GORGE_TEST_NAME << " ==\n";

    for (int prog = 0; prog < proc.getNumPrograms(); ++prog)
    {
        proc.loadPreset (prog);
        // silencio entre presets para que se apaguen las colas
        render (proc, 0.3, nullptr, [] (int, int, juce::MidiBuffer&) {});

        const bool mono = proc.apvts.getRawParameterValue ("voiceMode")->load() > 0.5f;
        const int sr = 48000;
        auto s = render (proc, 2.2, &demo, [&] (int pos, int block, juce::MidiBuffer& m)
        {
            if (mono)
            {
                // frase de bajo / lead
                const int notes[] = { 48, 55, 60, 58, 55, 51 };
                for (int k = 0; k < 6; ++k)
                {
                    noteEvents (m, pos, block, k * sr / 4, { notes[k] }, true);
                    noteEvents (m, pos, block, k * sr / 4 + sr / 5, { notes[k] }, false);
                }
            }
            else
            {
                noteEvents (m, pos, block, 0, { 60, 64, 67, 71 }, true);
                noteEvents (m, pos, block, sr * 3 / 2, { 60, 64, 67, 71 }, false);
            }
        });

        const double rms = std::sqrt (s.sumSq / (double) std::max (1L, s.n));
        const bool ok = ! s.bad && s.peak > 0.01f && s.peak <= 1.0f;
        if (! ok) ++failures;
        std::cout << (ok ? "  OK   " : "  FAIL ") << juce::String (prog + 1).paddedLeft ('0', 2)
                  << " " << proc.getProgramName (prog).paddedRight (' ', 16)
                  << " peak " << juce::String (s.peak, 3) << "  rms " << juce::String (rms, 4) << "\n";
    }

    // ---- arpegiador sincronizado: sin host corre con reloj interno a 120 BPM
    {
        proc.loadPreset (0);
        proc.apvts.getParameter ("arpOn")->setValueNotifyingHost (1.0f);
        render (proc, 0.05, nullptr, [] (int, int, juce::MidiBuffer&) {});
        auto s = render (proc, 2.0, &demo, [&] (int pos, int block, juce::MidiBuffer& m)
        {
            noteEvents (m, pos, block, 100, { 60, 64, 67 }, true);
            noteEvents (m, pos, block, 90000, { 60, 64, 67 }, false);
        });
        const bool ok = ! s.bad && s.peak > 0.01f;
        if (! ok) ++failures;
        std::cout << (ok ? "  OK   " : "  FAIL ") << "arpegiador        peak " << juce::String (s.peak, 3) << "\n";
        proc.apvts.getParameter ("arpOn")->setValueNotifyingHost (0.0f);
    }

    // ---- teclado en pantalla + sustain + bloques irregulares
    {
        proc.loadPreset (0);
        proc.keyboardState.noteOn (1, 62, 0.9f);
        proc.uiHold = true;
        auto s = render (proc, 0.5, nullptr, [] (int, int, juce::MidiBuffer&) {}, 37);
        proc.keyboardState.noteOff (1, 62, 0.0f);
        proc.uiHold = false;
        render (proc, 0.5, nullptr, [] (int, int, juce::MidiBuffer&) {}, 1024);
        const bool ok = ! s.bad && s.peak > 0.01f;
        if (! ok) ++failures;
        std::cout << (ok ? "  OK   " : "  FAIL ") << "teclado en pantalla peak " << juce::String (s.peak, 3) << "\n";
    }

    // ---- estado: guardar / restaurar
    {
        proc.loadPreset (2);
        proc.apvts.getParameter ("lpCutoff")->setValueNotifyingHost (0.123f);
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        GorgeAudioProcessor other;
        other.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = other.getCurrentProgram() == 2
                     && std::abs (other.apvts.getParameter ("lpCutoff")->getValue() - 0.123f) < 1.0e-4f;
        if (! ok) ++failures;
        std::cout << (ok ? "  OK   " : "  FAIL ") << "guardar/restaurar estado\n";
    }

    // ---- WAV de demo
    {
        juce::File wavFile = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String ("demo_") + GORGE_TEST_NAME + ".wav");
        wavFile.deleteFile();
        juce::WavAudioFormat wav;
        if (auto stream = std::unique_ptr<juce::OutputStream> (wavFile.createOutputStream()))
            if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), 48000.0, 2, 16, {}, 0)))
            {
                stream.release();
                writer->writeFromAudioSampleBuffer (demo, 0, demo.getNumSamples());
            }
    }

    // ---- captura de la interfaz
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        proc.keyboardState.noteOn (1, 60, 1.0f);
        proc.keyboardState.noteOn (1, 64, 1.0f);
        proc.keyboardState.noteOn (1, 67, 1.0f);
        juce::Thread::sleep (100);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File png = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String ("ui_") + GORGE_TEST_NAME + ".png");
        png.deleteFile();
        juce::PNGImageFormat fmt;
        if (auto os = std::unique_ptr<juce::OutputStream> (png.createOutputStream()))
            fmt.writeImageToStream (img, *os);
        std::cout << "  captura: " << png.getFullPathName() << "\n";
    }

    std::cout << (failures == 0 ? "TODO OK\n" : "HAY FALLAS\n");
    return failures == 0 ? 0 : 1;
}
