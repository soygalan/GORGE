#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace gorge
{
inline float readFrac (const std::vector<float>& buf, int writePos, float delaySamples)
{
    const int size = (int) buf.size();
    float rp = (float) writePos - delaySamples;
    while (rp < 0.0f) rp += (float) size;
    const int i0 = (int) rp;
    const int i1 = (i0 + 1) % size;
    const float f = rp - (float) i0;
    return buf[(size_t) (i0 % size)] * (1.0f - f) + buf[(size_t) i1] * f;
}

// Chorus / ensemble estéreo (dos LFOs, como los BBD de los 80)
class Chorus
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        buf.assign ((size_t) (sr * 0.05) + 8, 0.0f);
        w = 0;
    }

    void process (const float* in, float* L, float* R, int n, float mix)
    {
        if (mix < 0.001f && lastMix < 0.001f)
        {
            for (int i = 0; i < n; ++i) { pushSample (in[i]); L[i] = R[i] = in[i]; }
            advancePhases (n);
            lastMix = mix;
            return;
        }
        const float sr = (float) sampleRate;
        const float twoPi = juce::MathConstants<float>::twoPi;
        for (int i = 0; i < n; ++i)
        {
            pushSample (in[i]);
            const float slow  = std::sin (twoPi * ph1);
            const float fastL = std::sin (twoPi * ph2);
            const float fastR = std::sin (twoPi * (ph2 + 0.33f));
            const float dL = (0.009f + 0.0025f * slow + 0.0003f * fastL) * sr;
            const float dR = (0.009f - 0.0025f * slow + 0.0003f * fastR) * sr;
            const int wp = (w + (int) buf.size() - 1) % (int) buf.size();
            const float wl = readFrac (buf, wp, dL);
            const float wr = readFrac (buf, wp, dR);
            const float m = lastMix + (mix - lastMix) * ((float) i / (float) n);
            const float dry = 1.0f - 0.35f * m;
            L[i] = in[i] * dry + wl * m * 0.8f;
            R[i] = in[i] * dry + wr * m * 0.8f;
            ph1 += 0.45f / sr; if (ph1 >= 1.0f) ph1 -= 1.0f;
            ph2 += 5.8f / sr;  if (ph2 >= 1.0f) ph2 -= 1.0f;
        }
        lastMix = mix;
    }

private:
    void pushSample (float x) { buf[(size_t) w] = x; w = (w + 1) % (int) buf.size(); }
    void advancePhases (int n)
    {
        ph1 = std::fmod (ph1 + 0.45f * (float) n / (float) sampleRate, 1.0f);
        ph2 = std::fmod (ph2 + 5.8f * (float) n / (float) sampleRate, 1.0f);
    }

    double sampleRate = 44100.0;
    std::vector<float> buf;
    int w = 0;
    float ph1 = 0.0f, ph2 = 0.0f, lastMix = 0.0f;
};

// Delay ping-pong con feedback filtrado
class PingPongDelay
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        bufL.assign ((size_t) (sr * 1.6) + 8, 0.0f);
        bufR.assign (bufL.size(), 0.0f);
        w = 0;
        smoothedDelay = -1.0f;
        lpL = lpR = 0.0f;
    }

    void clear()
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        lpL = lpR = 0.0f;
    }

    void process (float* L, float* R, int n, float mix, float timeSec, float feedback)
    {
        const float target = juce::jlimit (1.0f, (float) bufL.size() - 4.0f, timeSec * (float) sampleRate);
        if (smoothedDelay < 0.0f) smoothedDelay = target;
        const float damp = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 4500.0f / (float) sampleRate);
        const float fb = juce::jlimit (0.0f, 0.9f, feedback);
        const int size = (int) bufL.size();

        for (int i = 0; i < n; ++i)
        {
            smoothedDelay += (target - smoothedDelay) * 0.0005f;
            const float rl = readFrac (bufL, w, smoothedDelay);
            const float rr = readFrac (bufR, w, smoothedDelay);
            lpL += (rr - lpL) * damp;
            lpR += (rl - lpR) * damp;
            const float inMono = 0.5f * (L[i] + R[i]);
            bufL[(size_t) w] = inMono + lpL * fb;
            bufR[(size_t) w] = lpR * fb;
            L[i] += rl * mix;
            R[i] += rr * mix;
            w = (w + 1) % size;
        }
    }

private:
    double sampleRate = 44100.0;
    std::vector<float> bufL, bufR;
    int w = 0;
    float smoothedDelay = -1.0f, lpL = 0.0f, lpR = 0.0f;
};

// Limitador suave final: nunca supera 1.0
inline float softClip (float x)
{
    const float a = std::abs (x);
    if (a <= 0.8f) return x;
    const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
    return x < 0.0f ? -y : y;
}
} // namespace gorge
