#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gorge
{
// ============================================================================ utilidades
inline float fastTanh (float x)
{
    if (x > 3.0f)  return 1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    void seed (uint32_t v) { s = v ? v : 0x9E3779B9u; }
    float bipolar() // -1..1
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) s * (2.0f / 4294967296.0f) - 1.0f;
    }
};

inline float polyBlep (double t, double dt)
{
    if (t < dt)       { t /= dt;               return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

inline float oscillator (int wave, double t, double dt, float pw, Rng& rng)
{
    switch (wave)
    {
        case 0: // saw
            return (float) (2.0 * t - 1.0) - polyBlep (t, dt);
        case 1: // square / pulse
        {
            float v = t < pw ? 1.0f : -1.0f;
            v += polyBlep (t, dt);
            double t2 = t - pw;
            if (t2 < 0.0) t2 += 1.0;
            v -= polyBlep (t2, dt);
            return v;
        }
        case 2: // triangle
            return (float) (1.0 - 4.0 * std::abs (t - 0.5));
        case 3: // sine
            return (float) std::sin (juce::MathConstants<double>::twoPi * t);
        default: // noise
            return rng.bipolar();
    }
}

// ============================================================================ envolvente ADSR
class Envelope
{
public:
    enum class Stage { idle, attack, decay, sustain, release };

    void setSampleRate (double sr) { sampleRate = sr; }

    void setParams (float a, float d, float s, float r)
    {
        attackInc   = 1.0f / (float) (std::max (a, 0.0005f) * sampleRate);
        decayCoef   = coefFor (d);
        sustain     = s;
        releaseCoef = coefFor (r);
    }

    void noteOn()  { stage = Stage::attack; }
    void noteOff() { if (stage != Stage::idle) stage = Stage::release; }
    void reset()   { stage = Stage::idle; level = 0.0f; }

    bool isIdle() const { return stage == Stage::idle; }
    bool isSilentSustain() const { return stage == Stage::sustain && level < 1.0e-5f; }
    float getLevel() const { return level; }

    float next()
    {
        switch (stage)
        {
            case Stage::attack:
                level += attackInc;
                if (level >= 1.0f) { level = 1.0f; stage = Stage::decay; }
                break;
            case Stage::decay:
                level = sustain + (level - sustain) * decayCoef;
                if (std::abs (level - sustain) < 1.0e-4f) { level = sustain; stage = Stage::sustain; }
                break;
            case Stage::sustain:
                level += (sustain - level) * 0.002f;
                break;
            case Stage::release:
                level *= releaseCoef;
                if (level < 1.0e-5f) { level = 0.0f; stage = Stage::idle; }
                break;
            case Stage::idle:
                break;
        }
        return level;
    }

private:
    float coefFor (float seconds) const
    {
        // llega al ~1% del recorrido en "seconds"
        return (float) std::exp (-4.6 / (std::max (seconds, 0.0005f) * sampleRate));
    }

    double sampleRate = 44100.0;
    Stage stage = Stage::idle;
    float level = 0.0f, attackInc = 0.01f, decayCoef = 0.999f, sustain = 1.0f, releaseCoef = 0.999f;
};

// ============================================================================ filtro de estado variable (TPT)
struct Svf
{
    float ic1 = 0.0f, ic2 = 0.0f;
    void reset() { ic1 = ic2 = 0.0f; }

    inline void process (float v0, float g, float k, bool saturate, float& lp, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        if (saturate)
            ic1 = fastTanh (ic1 * 0.6f) * (1.0f / 0.6f);
        lp = v2;
        hp = v0 - k * v1 - v2;
    }
};

// ============================================================================ parámetros (se leen una vez por bloque)
struct EngineParams
{
    int   wave1 = 0, wave2 = 0;
    float osc2Semis = 0.0f;   // semitonos + cents/100
    float oscMix = 0.0f, subLevel = 0.0f, pulseWidth = 0.5f, fmAmount = 0.0f, fmEnv = 0.0f;
    float hpHz = 20.0f, lpHz = 8000.0f, resonance = 0.1f, filterEnv = 0.0f, keyTrack = 0.5f, drive = 0.0f;
    bool  slope24 = false;
    float fA = 0.005f, fD = 0.4f, fS = 0.5f, fR = 0.4f;
    float aA = 0.005f, aD = 0.4f, aS = 0.8f, aR = 0.35f;
    int   lfoWave = 0;
    float lfoRate = 5.0f, lfoPitch = 0.0f, lfoFilter = 0.0f, lfoPwm = 0.0f;
    int   voiceMode = 0;
    float glide = 0.0f;
    float bendRange = 2.0f;
    float velSens = 0.5f;
};

// Señales globales por muestra, compartidas por todas las voces
struct ModBuffers
{
    std::vector<float> lfo, pitch, lp, hp;
    void resize (int n) { lfo.resize ((size_t) n); pitch.resize ((size_t) n); lp.resize ((size_t) n); hp.resize ((size_t) n); }
};

// ============================================================================ voz
class Voice
{
public:
    void prepare (double sr, uint32_t seed)
    {
        sampleRate = sr;
        invSr = 1.0 / sr;
        ampEnv.setSampleRate (sr);
        filtEnv.setSampleRate (sr);
        rng.seed (seed);
    }

    void start (int newNote, float vel, float fromNote, uint64_t order, float analog)
    {
        const bool wasActive = active;
        note = newNote;
        targetNote = (float) newNote;
        currentNote = fromNote;
        velocity = vel;
        gate = true;
        sustained = false;
        active = true;
        age = order;
        pitchDrift  = analog * 0.05f * rng.bipolar();   // +-5 cents
        cutoffDrift = analog * 0.08f * rng.bipolar();   // +-0.08 octavas

        if (! wasActive)
        {
            lp1.reset(); lp2.reset(); hp1.reset();
            if (analog > 0.0f)
            {
                ph1 = 0.5 + 0.5 * rng.bipolar();
                ph2 = 0.5 + 0.5 * rng.bipolar();
            }
            else
            {
                ph1 = ph2 = 0.0;
            }
            phSub = 0.0;
        }
        ampEnv.noteOn();
        filtEnv.noteOn();
    }

    void glideTo (int newNote)
    {
        note = newNote;
        targetNote = (float) newNote;
    }

    void release()
    {
        gate = false;
        sustained = false;
        ampEnv.noteOff();
        filtEnv.noteOff();
    }

    void kill()
    {
        active = false; gate = false; sustained = false; note = -1;
        ampEnv.reset(); filtEnv.reset();
    }

    void render (float* out, int num, const EngineParams& p, const ModBuffers& mod, float glideCoef, bool nonlinear)
    {
        ampEnv.setParams (p.aA, p.aD, p.aS, p.aR);
        filtEnv.setParams (p.fA, p.fD, p.fS, p.fR);

        const float ratio2   = std::exp2 (p.osc2Semis / 12.0f);
        const float fmIndex  = p.fmAmount * p.fmAmount * 3.0f;
        const float velGain  = 1.0f - p.velSens + p.velSens * velocity;
        const float velEnv   = 1.0f - 0.5f * p.velSens + 0.5f * p.velSens * velocity;
        const float envOct   = p.filterEnv * 7.0f * velEnv;
        const float k1       = 2.0f - 1.97f * p.resonance;
        const float kButter  = 1.414f;
        const float driveIn  = 1.0f + 5.0f * p.drive;
        const float driveOut = 1.0f - 0.35f * p.drive;
        const float nyq      = (float) (sampleRate * 0.45);
        const float piOverSr = (float) (juce::MathConstants<double>::pi * invSr);
        const bool  useHp    = p.hpHz > 21.0f;
        const float gain     = (p.voiceMode == 0 ? 0.22f : 0.44f) * velGain; // mono: una sola voz, +6 dB

        for (int i = 0; i < num; ++i)
        {
            currentNote += (targetNote - currentNote) * glideCoef;

            const float lfo   = mod.lfo[(size_t) i];
            const float semis = currentNote + mod.pitch[(size_t) i] + pitchDrift;
            const double freq = 440.0 * std::exp2 ((semis - 69.0f) / 12.0f);
            const double dt1  = std::min (freq * invSr, 0.45);
            const double dt2  = std::min (dt1 * ratio2, 0.45);

            const float fenv = filtEnv.next();
            const float aenv = ampEnv.next();

            const float pw = juce::jlimit (0.05f, 0.95f, p.pulseWidth + p.lfoPwm * 0.45f * lfo);

            const float o2 = oscillator (p.wave2, ph2, dt2, pw, rng);
            double t1 = ph1;
            if (fmIndex > 0.0f)
            {
                t1 += (double) (fmIndex * (1.0f - p.fmEnv + p.fmEnv * fenv) * o2);
                t1 -= std::floor (t1);
            }
            const float o1  = oscillator (p.wave1, t1, dt1, pw, rng);
            float sub = phSub < 0.5 ? 1.0f : -1.0f;
            sub += polyBlep (phSub, dt1 * 0.5);
            { double ts = phSub - 0.5; if (ts < 0.0) ts += 1.0; sub -= polyBlep (ts, dt1 * 0.5); }

            ph1 += dt1;        if (ph1 >= 1.0) ph1 -= 1.0;
            ph2 += dt2;        if (ph2 >= 1.0) ph2 -= 1.0;
            phSub += dt1 * 0.5; if (phSub >= 1.0) phSub -= 1.0;

            float x = o1 * (1.0f - p.oscMix) + o2 * p.oscMix + sub * p.subLevel;

            if (p.drive > 0.001f)
                x = fastTanh (x * driveIn) * driveOut;

            float lpOut, hpOut;

            if (useHp)
            {
                const float g = std::tan (std::min (mod.hp[(size_t) i], nyq) * piOverSr);
                hp1.process (x, g, 1.414f, false, lpOut, hpOut);
                x = hpOut;
            }

            const float oct = envOct * fenv
                            + p.lfoFilter * lfo * 3.0f
                            + p.keyTrack * (currentNote - 60.0f) / 12.0f
                            + cutoffDrift;
            const float cutoff = juce::jlimit (20.0f, nyq, mod.lp[(size_t) i] * std::exp2 (oct));
            const float g = std::tan (cutoff * piOverSr);

            if (p.slope24)
            {
                lp1.process (x, g, kButter, false, lpOut, hpOut);
                lp2.process (lpOut, g, k1, nonlinear, lpOut, hpOut);
            }
            else
            {
                lp1.process (x, g, k1, nonlinear, lpOut, hpOut);
            }

            out[i] += lpOut * aenv * gain;

            if (ampEnv.isIdle())
            {
                kill();
                break;
            }
        }

        if (active && ampEnv.isSilentSustain())
            kill();
    }

    // estado público (lo maneja el motor)
    int note = -1;
    bool active = false, gate = false, sustained = false;
    uint64_t age = 0;
    float targetNote = 60.0f, currentNote = 60.0f;

    float getAmpLevel() const { return ampEnv.getLevel(); }

private:
    double sampleRate = 44100.0, invSr = 1.0 / 44100.0;
    double ph1 = 0.0, ph2 = 0.0, phSub = 0.0;
    float velocity = 1.0f, pitchDrift = 0.0f, cutoffDrift = 0.0f;
    Envelope ampEnv, filtEnv;
    Svf lp1, lp2, hp1;
    Rng rng;
};

// ============================================================================ motor polifónico / monofónico
class SynthEngine
{
public:
    static constexpr int maxVoicesTotal = 16;

    void setModel (int maxVoicesIn, float analogIn, bool nonlinearIn)
    {
        maxVoices = juce::jlimit (1, maxVoicesTotal, maxVoicesIn);
        analog = analogIn;
        nonlinear = nonlinearIn;
    }

    void prepare (double sr, int maxBlock)
    {
        sampleRate = sr;
        mod.resize (std::max (maxBlock, 16));
        for (int i = 0; i < maxVoicesTotal; ++i)
            voices[(size_t) i].prepare (sr, 0x1234567u + (uint32_t) i * 7919u);
        lfoRng.seed (0xC0FFEEu);
        monoStack.reserve (256);
        smoothedLp = params.lpHz;
        smoothedHp = params.hpHz;
        allNotesOff (true);
    }

    void setParams (const EngineParams& p)
    {
        if (p.voiceMode != params.voiceMode)
            allNotesOff (false);
        params = p;
    }

    void setBend (float v) { bendTarget = juce::jlimit (-1.0f, 1.0f, v); }
    void setMod (float v)  { modTarget  = juce::jlimit (0.0f, 1.0f, v); }

    int countActiveVoices() const
    {
        int n = 0;
        for (auto& v : voices) n += v.active ? 1 : 0;
        return n;
    }

    // -------------------------------------------------------------- eventos
    void noteOn (int note, float velocity)
    {
        if (params.voiceMode == 0)
            polyNoteOn (note, velocity);
        else
            monoNoteOn (note, velocity);
        lastNote = note;
    }

    void noteOff (int note)
    {
        if (params.voiceMode == 0)
        {
            for (int i = 0; i < maxVoices; ++i)
            {
                auto& v = voices[(size_t) i];
                if (v.active && v.gate && v.note == note && ! v.sustained)
                {
                    if (sustainDown) v.sustained = true;
                    else             v.release();
                }
            }
        }
        else
        {
            monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
            auto& v = voices[0];
            if (monoStack.empty())
            {
                if (v.active && v.gate && v.note == note)
                {
                    if (sustainDown) v.sustained = true;
                    else             v.release();
                }
            }
            else if (v.active && v.note == note)
            {
                v.glideTo (monoStack.back());
            }
        }
    }

    void setSustain (bool down)
    {
        if (down == sustainDown) return;
        sustainDown = down;
        if (! down)
            for (auto& v : voices)
                if (v.active && v.sustained)
                    v.release();
    }

    void allNotesOff (bool hardKill)
    {
        monoStack.clear();
        for (auto& v : voices)
        {
            if (hardKill) v.kill();
            else if (v.active) v.release();
        }
    }

    // -------------------------------------------------------------- audio (mono)
    void render (float* out, int num)
    {
        if (num <= 0) return;
        if ((size_t) num > mod.lfo.size()) mod.resize (num);

        const float smooth = 1.0f - std::exp (-1.0f / (0.005f * (float) sampleRate)); // ~5 ms
        const float lfoInc = (float) (params.lfoRate / sampleRate);
        const float vibSemis = params.lfoPitch * params.lfoPitch * 12.0f;

        for (int i = 0; i < num; ++i)
        {
            smoothedLp   += (params.lpHz - smoothedLp) * smooth;
            smoothedHp   += (params.hpHz - smoothedHp) * smooth;
            bendSmoothed += (bendTarget - bendSmoothed) * smooth;
            modSmoothed  += (modTarget - modSmoothed) * smooth;

            float l = 0.0f;
            switch (params.lfoWave)
            {
                case 0:  l = 1.0f - 4.0f * std::abs (lfoPhase - 0.5f); break;
                case 1:  l = 2.0f * lfoPhase - 1.0f; break;
                case 2:  l = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
                default: l = lfoHeld; break;
            }
            lfoPhase += lfoInc;
            if (lfoPhase >= 1.0f)
            {
                lfoPhase -= 1.0f;
                lfoHeld = lfoRng.bipolar();
            }

            mod.lfo[(size_t) i]   = l;
            mod.pitch[(size_t) i] = bendSmoothed * params.bendRange + (vibSemis + modSmoothed * 0.6f) * l;
            mod.lp[(size_t) i]    = smoothedLp;
            mod.hp[(size_t) i]    = smoothedHp;
        }

        const float glideCoef = params.glide > 0.0005f
                                    ? 1.0f - std::exp (-1.0f / (params.glide * 0.25f * (float) sampleRate))
                                    : 1.0f;

        for (int i = 0; i < maxVoicesTotal; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.active)
                v.render (out, num, params, mod, juce::exactlyEqual (v.currentNote, v.targetNote) ? 1.0f : glideCoef, nonlinear);
        }
    }

private:
    void polyNoteOn (int note, float velocity)
    {
        Voice* target = nullptr;

        for (int i = 0; i < maxVoices && target == nullptr; ++i)
            if (voices[(size_t) i].active && voices[(size_t) i].note == note)
                target = &voices[(size_t) i];

        for (int i = 0; i < maxVoices && target == nullptr; ++i)
            if (! voices[(size_t) i].active)
                target = &voices[(size_t) i];

        if (target == nullptr) // robar: primero la más vieja ya soltada, si no la más vieja
        {
            for (int pass = 0; pass < 2 && target == nullptr; ++pass)
            {
                uint64_t oldest = UINT64_MAX;
                for (int i = 0; i < maxVoices; ++i)
                {
                    auto& v = voices[(size_t) i];
                    const bool candidate = pass == 1 || (! v.gate || v.sustained);
                    if (candidate && v.age < oldest) { oldest = v.age; target = &v; }
                }
            }
        }

        const float from = (params.glide > 0.0005f && lastNote >= 0) ? (float) lastNote : (float) note;
        target->start (note, velocity, from, ++ageCounter, analog);
    }

    void monoNoteOn (int note, float velocity)
    {
        auto& v = voices[0];
        const bool wasHeld = ! monoStack.empty();
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);

        const bool legatoMode = params.voiceMode == 2;
        if (legatoMode && wasHeld && v.active && v.gate)
        {
            v.glideTo (note);
            return;
        }

        float from = (float) note;
        if (params.glide > 0.0005f && ! legatoMode)
            from = v.active ? v.currentNote : (lastNote >= 0 ? (float) lastNote : (float) note);

        v.start (note, velocity, from, ++ageCounter, analog);
    }

    double sampleRate = 44100.0;
    std::array<Voice, maxVoicesTotal> voices;
    int maxVoices = 16;
    float analog = 0.0f;
    bool nonlinear = false;
    EngineParams params;
    ModBuffers mod;
    std::vector<int> monoStack;
    bool sustainDown = false;
    int lastNote = -1;
    uint64_t ageCounter = 0;

    float lfoPhase = 0.0f, lfoHeld = 0.0f;
    Rng lfoRng;
    float smoothedLp = 8000.0f, smoothedHp = 20.0f;
    float bendTarget = 0.0f, bendSmoothed = 0.0f, modTarget = 0.0f, modSmoothed = 0.0f;
};
} // namespace gorge
