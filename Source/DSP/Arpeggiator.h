#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace gorge
{
struct ArpEvent
{
    int time;   // muestra dentro del bloque
    int note;
    float velocity;
    bool on;
};

// Arpegiador estilo KORG: UP / DOWN / UP-DN / RAND / ORDEN, 1-4 octavas, gate, latch.
// Se sincroniza con el tempo del host; si el transporte está parado corre con reloj propio.
class Arpeggiator
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        held.reserve (128);
        pattern.reserve (512);
        sorted.reserve (128);
        reset();
    }

    void reset()
    {
        held.clear();
        down.fill (false);
        downCount = 0;
        running = false;
        playing = -1;
        step = 0;
        offCountdown = -1;
        samplesToNext = 0.0;
    }

    void setParams (int modeIn, double stepBeatsIn, int octavesIn, float gateIn, bool latchIn)
    {
        mode = modeIn;
        stepBeats = stepBeatsIn;
        octaves = juce::jlimit (1, 4, octavesIn);
        gate = gateIn;
        latch = latchIn;
    }

    void beginBlock (double bpm, bool hostPlaying, double ppq, bool ppqValid, std::vector<ArpEvent>& out)
    {
        stepSamples = std::max (1.0, stepBeats * 60.0 / std::max (bpm, 20.0) * sampleRate);
        synced = hostPlaying && ppqValid;

        if (synced)
        {
            const double posSteps = ppq / stepBeats;
            const double frac = posSteps - std::floor (posSteps);
            const double expected = frac < 1.0e-6 ? 0.0 : (1.0 - frac) * stepSamples;

            if (! wasSynced)
                samplesToNext = expected;
            else
            {
                const double diff = std::abs (samplesToNext - expected);
                if (diff > 2.0 && std::abs (diff - stepSamples) > 2.0)
                    samplesToNext = expected;
            }
        }
        wasSynced = synced;

        // si se apagó el latch y no hay teclas apretadas, se corta
        if (! latch && downCount == 0 && ! held.empty())
        {
            held.clear();
            stop (0, out);
        }
    }

    void noteOn (int note, float velocity, int time, std::vector<ArpEvent>& out)
    {
        juce::ignoreUnused (out);
        if (note < 0 || note > 127) return;

        if (downCount == 0 && latch)
            held.clear(); // frase nueva reemplaza a la que quedó enganchada

        if (! down[(size_t) note]) { down[(size_t) note] = true; ++downCount; }

        auto it = std::find_if (held.begin(), held.end(), [note] (const Held& h) { return h.note == note; });
        if (it == held.end()) held.push_back ({ note, velocity });
        else                  it->velocity = velocity;

        if (! running)
        {
            running = true;
            step = 0;
            if (! synced) samplesToNext = 0.0;
        }
        juce::ignoreUnused (time);
    }

    void noteOff (int note, int time, std::vector<ArpEvent>& out)
    {
        if (note < 0 || note > 127 || ! down[(size_t) note]) return;
        down[(size_t) note] = false;
        --downCount;

        if (! latch)
        {
            held.erase (std::remove_if (held.begin(), held.end(), [note] (const Held& h) { return h.note == note; }), held.end());
            if (held.empty())
                stop (time, out);
        }
    }

    void stop (int time, std::vector<ArpEvent>& out)
    {
        if (playing >= 0)
            out.push_back ({ time, playing, 0.0f, false });
        playing = -1;
        offCountdown = -1;
        running = false;
    }

    // Avanza [start, start+num) y agrega eventos de nota en orden temporal
    void advance (int start, int num, std::vector<ArpEvent>& out)
    {
        if (! running)
        {
            if (synced)
            {
                samplesToNext -= num;
                while (samplesToNext < 0.0) samplesToNext += stepSamples;
            }
            return;
        }

        int pos = start;
        const int end = start + num;

        for (;;)
        {
            if (offCountdown == 0)
            {
                if (playing >= 0) out.push_back ({ pos, playing, 0.0f, false });
                playing = -1;
                offCountdown = -1;
            }

            if (samplesToNext < 0.5)
            {
                triggerStep (pos, out);
                samplesToNext += stepSamples;
                if (samplesToNext < 0.5) samplesToNext = stepSamples;
            }

            if (pos >= end) break;

            int s = end - pos;
            s = std::min (s, std::max (1, (int) std::ceil (samplesToNext - 0.5)));
            if (offCountdown > 0) s = std::min (s, offCountdown);

            pos += s;
            samplesToNext -= s;
            if (offCountdown > 0) offCountdown -= s;
        }
    }

private:
    struct Held { int note; float velocity; };

    void triggerStep (int time, std::vector<ArpEvent>& out)
    {
        if (playing >= 0)
        {
            out.push_back ({ time, playing, 0.0f, false });
            playing = -1;
        }
        if (held.empty()) return;

        pattern.clear();
        std::vector<Held>& src = held;
        sorted.assign (src.begin(), src.end());
        if (mode != 4)
            std::sort (sorted.begin(), sorted.end(), [] (const Held& a, const Held& b) { return a.note < b.note; });

        for (int o = 0; o < octaves; ++o)
            for (auto& h : sorted)
                if (h.note + 12 * o <= 127)
                    pattern.push_back ({ h.note + 12 * o, h.velocity });

        const int len = (int) pattern.size();
        if (len == 0) return;

        int idx = 0;
        switch (mode)
        {
            case 1: idx = len - 1 - (int) (step % (uint64_t) len); break;
            case 2:
            {
                if (len == 1) { idx = 0; break; }
                const int cycle = 2 * len - 2;
                const int i = (int) (step % (uint64_t) cycle);
                idx = i < len ? i : cycle - i;
                break;
            }
            case 3: idx = random.nextInt (len); break;
            default: idx = (int) (step % (uint64_t) len); break;
        }
        ++step;

        const auto& h = pattern[(size_t) idx];
        out.push_back ({ time, h.note, h.velocity, true });
        playing = h.note;

        const double len01 = gate * stepSamples;
        offCountdown = (len01 >= stepSamples - 1.0) ? -1 : std::max (1, (int) len01);
    }

    double sampleRate = 44100.0, stepBeats = 0.25, stepSamples = 5512.5, samplesToNext = 0.0;
    int mode = 0, octaves = 1;
    float gate = 0.5f;
    bool latch = false, running = false, synced = false, wasSynced = false;
    std::vector<Held> held, sorted, pattern;
    std::array<bool, 128> down {};
    int downCount = 0, playing = -1, offCountdown = -1;
    uint64_t step = 0;
    juce::Random random { 0x5EED };
};
} // namespace gorge
