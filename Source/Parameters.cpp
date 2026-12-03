#include "Parameters.h"

namespace gorge
{
namespace
{
using juce::String;

String hzText (float v, int)      { return v >= 1000.0f ? String (v / 1000.0f, 2) + " KHZ" : String (juce::roundToInt (v)) + " HZ"; }
String secText (float v, int)     { return v < 1.0f ? String (juce::roundToInt (v * 1000.0f)) + " MS" : String (v, 2) + " S"; }
String pctText (float v, int)     { return String (juce::roundToInt (v * 100.0f)) + " %"; }
String bipolarText (float v, int) { const int p = juce::roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + String (p) + " %"; }
String centText (float v, int)    { const int c = juce::roundToInt (v); return (c > 0 ? "+" : "") + String (c) + " CT"; }
String dbText (float v, int)      { return (v > 0.0f ? "+" : "") + String (v, 1) + " DB"; }
String rateText (float v, int)    { return String (v, v < 10.0f ? 2 : 1) + " HZ"; }

juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
{
    juce::NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

template <typename Fn>
std::unique_ptr<juce::AudioParameterFloat> flt (const char* id, const char* name, juce::NormalisableRange<float> range, float def, Fn&& text)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def,
                                                        juce::AudioParameterFloatAttributes().withStringFromValueFunction (text));
}

std::unique_ptr<juce::AudioParameterFloat> unit (const char* id, const char* name, float def)
{
    return flt (id, name, { 0.0f, 1.0f }, def, pctText);
}

std::unique_ptr<juce::AudioParameterChoice> choice (const char* id, const char* name, juce::StringArray items, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def);
}

std::unique_ptr<juce::AudioParameterInt> integer (const char* id, const char* name, int lo, int hi, int def, bool signedText, const char* suffix)
{
    return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([signedText, suffix] (int v, int)
        {
            return (signedText && v > 0 ? "+" : "") + String (v) + suffix;
        }));
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    const juce::StringArray waves { "SAW", "SQR", "TRI", "SINE", "NOISE" };

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Osciladores
    layout.add (choice ("osc1Wave", "Osc 1 Wave", waves, 0));
    layout.add (choice ("osc2Wave", "Osc 2 Wave", waves, 0));
    layout.add (integer ("osc2Semi", "Osc 2 Semitones", -24, 24, 0, true, " ST"));
    layout.add (flt ("osc2Fine", "Osc 2 Fine", { -50.0f, 50.0f }, 0.0f, centText));
    layout.add (unit ("oscMix", "Osc Mix", 0.0f));
    layout.add (unit ("subLevel", "Sub Osc", 0.0f));
    layout.add (flt ("pulseWidth", "Pulse Width", { 0.05f, 0.95f }, 0.5f, pctText));
    layout.add (unit ("fmAmount", "FM Amount", 0.0f));
    layout.add (unit ("fmEnv", "FM Envelope", 0.0f));

    // Filtro
    layout.add (flt ("hpCutoff", "HP Cutoff", skewed (20.0f, 4000.0f, 300.0f), 20.0f, hzText));
    layout.add (flt ("lpCutoff", "LP Cutoff", skewed (20.0f, 20000.0f, 1000.0f), 8000.0f, hzText));
    layout.add (unit ("resonance", "Resonance", 0.1f));
    layout.add (flt ("filterEnv", "Filter Env Amount", { -1.0f, 1.0f }, 0.0f, bipolarText));
    layout.add (unit ("keyTrack", "Key Track", 0.5f));
    layout.add (unit ("drive", "Drive", 0.0f));
    layout.add (choice ("lpSlope", "LP Slope", { "12DB", "24DB" }, 0));

    // Envolventes
    const auto envRange = skewed (0.001f, 10.0f, 0.5f);
    layout.add (flt ("fAttack",  "Filter Attack",  envRange, 0.005f, secText));
    layout.add (flt ("fDecay",   "Filter Decay",   envRange, 0.4f,   secText));
    layout.add (unit ("fSustain", "Filter Sustain", 0.5f));
    layout.add (flt ("fRelease", "Filter Release", envRange, 0.4f,   secText));
    layout.add (flt ("aAttack",  "Amp Attack",  envRange, 0.005f, secText));
    layout.add (flt ("aDecay",   "Amp Decay",   envRange, 0.4f,   secText));
    layout.add (unit ("aSustain", "Amp Sustain", 0.8f));
    layout.add (flt ("aRelease", "Amp Release", envRange, 0.35f,  secText));

    // LFO
    layout.add (choice ("lfoWave", "LFO Wave", { "TRI", "SAW", "SQR", "S&H" }, 0));
    layout.add (flt ("lfoRate", "LFO Rate", skewed (0.05f, 30.0f, 4.0f), 5.0f, rateText));
    layout.add (unit ("lfoPitch",  "LFO > Pitch",  0.0f));
    layout.add (unit ("lfoFilter", "LFO > Filter", 0.0f));
    layout.add (unit ("lfoPwm",    "LFO > PWM",    0.0f));

    // Voces
    layout.add (choice ("voiceMode", "Voice Mode", { "POLY", "MONO", "LEGATO" }, 0));
    layout.add (flt ("glide", "Glide", skewed (0.0f, 2.0f, 0.3f), 0.0f, secText));
    layout.add (integer ("bendRange", "Bend Range", 1, 12, 2, false, " ST"));

    // Efectos
    layout.add (unit ("chorus", "Chorus / Ensemble", 0.0f));
    layout.add (unit ("delayMix", "Delay Mix", 0.0f));
    layout.add (flt ("delayTime", "Delay Time", skewed (0.02f, 1.5f, 0.4f), 0.35f, secText));
    layout.add (flt ("delayFeedback", "Delay Feedback", { 0.0f, 0.9f }, 0.35f, pctText));
    layout.add (unit ("reverb", "Reverb", 0.0f));

    // Salida
    layout.add (unit ("velSens", "Velocity Sens", 0.5f));
    layout.add (flt ("volume", "Volume", { -36.0f, 6.0f }, -6.0f, dbText));

    // Arpegiador
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "arpOn", 1 }, "Arp On", false));
    layout.add (choice ("arpMode", "Arp Mode", { "UP", "DOWN", "UP-DN", "RAND", "ORDEN" }, 0));
    layout.add (choice ("arpRate", "Arp Rate", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    layout.add (integer ("arpOctaves", "Arp Octaves", 1, 4, 1, false, " OCT"));
    layout.add (flt ("arpGate", "Arp Gate", { 0.05f, 1.0f }, 0.5f, pctText));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "arpLatch", 1 }, "Arp Latch", false));

    // Teclado
    layout.add (integer ("octave", "Octave Shift", -3, 3, 0, true, " OCT"));

    return layout;
}

double arpRateToBeats (int index)
{
    switch (index)
    {
        case 0:  return 1.0;
        case 1:  return 0.5;
        case 2:  return 1.0 / 3.0;
        case 3:  return 0.25;
        case 4:  return 1.0 / 6.0;
        case 5:  return 0.125;
        default: return 0.25;
    }
}
} // namespace gorge
