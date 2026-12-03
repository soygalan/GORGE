#include "Model.h"

namespace gorge
{
namespace
{
ModelInfo makeModel()
{
    ModelInfo m;
    using namespace juce;

#if GORGE_MODEL == 1
    // ------------------------------------------------------------------ M1
    m.shortName = "M1";
    m.tagline   = "MUSIC WORKSTATION  -  16 VOCES";
    m.maxVoices = 16;
    m.analog    = 0.0f;
    m.nonlinearFilter = false;
    m.accent     = Colour (0xff3cbcfc);
    m.accentDark = Colour (0xff0058a8);
    m.presets = {
        { "HOUSE PIANO", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine }, { "fmAmount", 0.55f }, { "fmEnv", 1.0f },
                           { "lpCutoff", 12000.0f }, { "resonance", 0.0f }, { "keyTrack", 0.0f },
                           { "fAttack", 0.001f }, { "fDecay", 1.6f }, { "fSustain", 0.0f }, { "fRelease", 0.5f },
                           { "aAttack", 0.001f }, { "aDecay", 3.0f }, { "aSustain", 0.0f }, { "aRelease", 0.45f },
                           { "velSens", 0.75f }, { "chorus", 0.2f }, { "reverb", 0.22f }, { "volume", -4.0f } } },
        { "ORGANO HOUSE", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine }, { "osc2Semi", 12.0f }, { "oscMix", 0.35f },
                            { "fmAmount", 0.35f }, { "fmEnv", 0.8f }, { "subLevel", 0.25f }, { "lpCutoff", 6000.0f },
                            { "fAttack", 0.001f }, { "fDecay", 0.25f }, { "fSustain", 0.2f },
                            { "aAttack", 0.002f }, { "aDecay", 0.4f }, { "aSustain", 0.6f }, { "aRelease", 0.06f },
                            { "velSens", 0.6f }, { "chorus", 0.15f }, { "reverb", 0.15f }, { "volume", -5.0f } } },
        { "UNIVERSO", { { "osc2Fine", 9.0f }, { "oscMix", 0.5f }, { "lpCutoff", 2200.0f }, { "resonance", 0.15f },
                        { "filterEnv", 0.25f }, { "lpSlope", 1.0f },
                        { "fAttack", 0.8f }, { "fDecay", 2.0f }, { "fSustain", 0.5f }, { "fRelease", 2.0f },
                        { "aAttack", 0.7f }, { "aDecay", 1.5f }, { "aSustain", 0.85f }, { "aRelease", 2.2f },
                        { "lfoFilter", 0.1f }, { "lfoRate", 0.3f },
                        { "chorus", 0.55f }, { "reverb", 0.5f }, { "delayMix", 0.15f }, { "delayTime", 0.45f }, { "volume", -8.0f } } },
        { "CAMPANAS", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine }, { "osc2Semi", 19.0f },
                        { "fmAmount", 0.6f }, { "fmEnv", 1.0f }, { "lpCutoff", 14000.0f }, { "resonance", 0.0f }, { "keyTrack", 0.0f },
                        { "fAttack", 0.001f }, { "fDecay", 1.5f }, { "fSustain", 0.05f }, { "fRelease", 1.5f },
                        { "aAttack", 0.001f }, { "aDecay", 3.5f }, { "aSustain", 0.0f }, { "aRelease", 1.8f },
                        { "reverb", 0.45f }, { "delayMix", 0.2f }, { "delayTime", 0.3f }, { "velSens", 0.6f }, { "volume", -5.0f } } },
        { "BAJO PICK", { { "osc2Wave", wave::square }, { "osc2Semi", -12.0f }, { "oscMix", 0.35f },
                         { "lpCutoff", 700.0f }, { "resonance", 0.25f }, { "filterEnv", 0.45f }, { "keyTrack", 0.3f },
                         { "fAttack", 0.001f }, { "fDecay", 0.35f }, { "fSustain", 0.1f }, { "fRelease", 0.15f },
                         { "aAttack", 0.001f }, { "aDecay", 0.9f }, { "aSustain", 0.4f }, { "aRelease", 0.12f },
                         { "voiceMode", vmode::mono }, { "drive", 0.15f }, { "volume", -1.0f } } },
        { "CUERDAS", { { "osc2Fine", 7.0f }, { "oscMix", 0.5f }, { "lpCutoff", 4500.0f }, { "resonance", 0.05f }, { "lpSlope", 1.0f },
                       { "fAttack", 0.3f }, { "fDecay", 1.0f }, { "fSustain", 0.7f }, { "fRelease", 1.0f },
                       { "aAttack", 0.35f }, { "aDecay", 1.0f }, { "aSustain", 0.9f }, { "aRelease", 1.1f },
                       { "lfoPitch", 0.08f }, { "lfoRate", 5.5f }, { "chorus", 0.6f }, { "reverb", 0.35f }, { "volume", -8.0f } } },
        { "BRONCES", { { "osc2Fine", 6.0f }, { "oscMix", 0.5f }, { "lpCutoff", 900.0f }, { "resonance", 0.15f }, { "filterEnv", 0.55f },
                       { "fAttack", 0.06f }, { "fDecay", 0.5f }, { "fSustain", 0.45f }, { "fRelease", 0.3f },
                       { "aAttack", 0.04f }, { "aDecay", 0.5f }, { "aSustain", 0.9f }, { "aRelease", 0.3f },
                       { "velSens", 0.6f }, { "reverb", 0.25f }, { "volume", -7.0f } } },
        { "FLAUTA", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::noise }, { "oscMix", 0.07f }, { "lpCutoff", 5000.0f },
                      { "resonance", 0.0f }, { "aAttack", 0.08f }, { "aDecay", 0.3f }, { "aSustain", 0.9f }, { "aRelease", 0.25f },
                      { "lfoPitch", 0.12f }, { "lfoRate", 5.2f }, { "reverb", 0.35f }, { "volume", -4.0f } } },
    };

#elif GORGE_MODEL == 20
    // ------------------------------------------------------------------ MS-20
    m.shortName = "MS-20";
    m.tagline   = "SINTETIZADOR MONOFONICO  -  FILTRO HP+LP";
    m.maxVoices = 8;
    m.analog    = 1.0f;
    m.nonlinearFilter = true;
    m.accent     = Colour (0xfff87858);
    m.accentDark = Colour (0xffa81000);
    m.presets = {
        { "MS BAJO", { { "voiceMode", vmode::mono }, { "osc2Wave", wave::square }, { "osc2Semi", -12.0f }, { "oscMix", 0.45f },
                       { "lpCutoff", 380.0f }, { "resonance", 0.55f }, { "filterEnv", 0.6f }, { "keyTrack", 0.4f },
                       { "fAttack", 0.001f }, { "fDecay", 0.25f }, { "fSustain", 0.1f }, { "fRelease", 0.12f },
                       { "aAttack", 0.001f }, { "aDecay", 0.3f }, { "aSustain", 0.85f }, { "aRelease", 0.08f },
                       { "drive", 0.4f }, { "glide", 0.02f }, { "volume", -2.0f } } },
        { "ACIDO 20", { { "voiceMode", vmode::legato }, { "lpCutoff", 500.0f }, { "resonance", 0.85f }, { "filterEnv", 0.7f },
                        { "fAttack", 0.001f }, { "fDecay", 0.2f }, { "fSustain", 0.05f }, { "fRelease", 0.1f },
                        { "aAttack", 0.001f }, { "aDecay", 0.4f }, { "aSustain", 0.7f }, { "aRelease", 0.06f },
                        { "drive", 0.6f }, { "glide", 0.07f }, { "delayMix", 0.2f }, { "delayTime", 0.3f }, { "volume", -5.0f } } },
        { "GRITO LEAD", { { "voiceMode", vmode::legato }, { "osc2Wave", wave::square }, { "osc2Fine", 8.0f }, { "oscMix", 0.5f },
                          { "hpCutoff", 180.0f }, { "lpCutoff", 2200.0f }, { "resonance", 0.75f }, { "filterEnv", 0.3f },
                          { "fDecay", 0.5f }, { "fSustain", 0.4f }, { "drive", 0.7f }, { "lfoPitch", 0.1f }, { "lfoRate", 5.5f },
                          { "glide", 0.08f }, { "delayMix", 0.25f }, { "delayTime", 0.37f }, { "delayFeedback", 0.4f }, { "volume", -10.0f } } },
        { "ZAP", { { "voiceMode", vmode::mono }, { "osc1Wave", wave::square }, { "lpCutoff", 120.0f }, { "resonance", 0.92f },
                   { "filterEnv", 1.0f }, { "fAttack", 0.001f }, { "fDecay", 0.12f }, { "fSustain", 0.0f }, { "fRelease", 0.05f },
                   { "aAttack", 0.001f }, { "aDecay", 0.25f }, { "aSustain", 0.0f }, { "aRelease", 0.1f }, { "drive", 0.3f }, { "volume", -6.0f } } },
        { "VIENTO", { { "osc1Wave", wave::noise }, { "lpCutoff", 1200.0f }, { "resonance", 0.8f }, { "lfoFilter", 0.5f },
                      { "lfoRate", 0.15f }, { "aAttack", 1.0f }, { "aDecay", 1.0f }, { "aSustain", 1.0f }, { "aRelease", 2.5f },
                      { "reverb", 0.5f }, { "volume", -4.0f } } },
        { "QUINTA LEAD", { { "voiceMode", vmode::legato }, { "osc2Semi", 7.0f }, { "oscMix", 0.45f }, { "lpCutoff", 1500.0f },
                           { "resonance", 0.4f }, { "filterEnv", 0.35f }, { "fAttack", 0.01f }, { "fDecay", 0.6f }, { "fSustain", 0.3f },
                           { "glide", 0.05f }, { "drive", 0.35f }, { "delayMix", 0.2f }, { "volume", -6.0f } } },
        { "SUB BAJO", { { "voiceMode", vmode::mono }, { "osc1Wave", wave::triangle }, { "osc2Wave", wave::sine }, { "osc2Semi", -12.0f },
                        { "oscMix", 0.5f }, { "lpCutoff", 900.0f }, { "resonance", 0.0f },
                        { "aAttack", 0.002f }, { "aDecay", 0.3f }, { "aSustain", 0.9f }, { "aRelease", 0.1f }, { "drive", 0.2f }, { "volume", 0.0f } } },
        { "SIRENA", { { "voiceMode", vmode::mono }, { "osc1Wave", wave::square }, { "lfoPitch", 0.6f }, { "lfoRate", 1.5f },
                      { "lpCutoff", 3000.0f }, { "resonance", 0.5f }, { "drive", 0.5f }, { "volume", -6.0f } } },
    };

#elif GORGE_MODEL == 6
    // ------------------------------------------------------------------ POLY-6
    m.shortName = "POLY-6";
    m.tagline   = "POLIFONICO PROGRAMABLE  -  6 VOCES";
    m.maxVoices = 6;
    m.analog    = 0.7f;
    m.nonlinearFilter = false;
    m.accent     = Colour (0xff58d854);
    m.accentDark = Colour (0xff00a800);
    m.presets = {
        { "POLY BRONCES", { { "subLevel", 0.3f }, { "lpSlope", 1.0f }, { "lpCutoff", 1400.0f }, { "resonance", 0.15f }, { "filterEnv", 0.45f },
                            { "fAttack", 0.02f }, { "fDecay", 0.6f }, { "fSustain", 0.5f }, { "fRelease", 0.3f },
                            { "aAttack", 0.02f }, { "aDecay", 0.5f }, { "aSustain", 0.9f }, { "aRelease", 0.3f },
                            { "chorus", 0.35f }, { "volume", -8.0f } } },
        { "ENSEMBLE", { { "osc2Fine", 7.0f }, { "oscMix", 0.4f }, { "lpCutoff", 3500.0f }, { "aAttack", 0.4f }, { "aRelease", 1.2f },
                        { "chorus", 0.9f }, { "reverb", 0.25f }, { "volume", -8.0f } } },
        { "PAD PWM", { { "osc1Wave", wave::square }, { "pulseWidth", 0.35f }, { "lfoPwm", 0.55f }, { "lfoRate", 0.6f },
                       { "lpCutoff", 2500.0f }, { "resonance", 0.1f }, { "lpSlope", 1.0f },
                       { "aAttack", 0.5f }, { "aDecay", 1.0f }, { "aSustain", 0.9f }, { "aRelease", 1.5f },
                       { "chorus", 0.6f }, { "reverb", 0.4f }, { "volume", -14.0f } } },
        { "STAB HOUSE", { { "osc2Fine", 5.0f }, { "oscMix", 0.4f }, { "lpCutoff", 1800.0f }, { "resonance", 0.2f }, { "filterEnv", 0.35f },
                          { "fAttack", 0.001f }, { "fDecay", 0.2f }, { "fSustain", 0.0f }, { "fRelease", 0.2f },
                          { "aAttack", 0.001f }, { "aDecay", 0.35f }, { "aSustain", 0.0f }, { "aRelease", 0.2f },
                          { "chorus", 0.4f }, { "delayMix", 0.2f }, { "delayTime", 0.375f }, { "delayFeedback", 0.3f },
                          { "reverb", 0.2f }, { "volume", -7.0f } } },
        { "BAJO POLY", { { "voiceMode", vmode::mono }, { "subLevel", 0.6f }, { "lpCutoff", 500.0f }, { "resonance", 0.3f },
                         { "filterEnv", 0.5f }, { "lpSlope", 1.0f }, { "fDecay", 0.3f }, { "fSustain", 0.1f },
                         { "aSustain", 0.8f }, { "aRelease", 0.1f }, { "volume", -5.0f } } },
        { "ARPEGIO", { { "osc1Wave", wave::square }, { "pulseWidth", 0.25f }, { "lpCutoff", 3000.0f }, { "filterEnv", 0.3f },
                       { "fDecay", 0.1f }, { "fSustain", 0.0f }, { "aDecay", 0.2f }, { "aSustain", 0.0f }, { "aRelease", 0.1f },
                       { "arpOn", 1.0f }, { "arpMode", arpMd::up }, { "arpRate", arpRt::sixteenth }, { "arpOctaves", 2.0f },
                       { "delayMix", 0.3f }, { "delayTime", 0.375f }, { "delayFeedback", 0.4f },
                       { "reverb", 0.2f }, { "chorus", 0.3f }, { "volume", -8.0f } } },
        { "OCHENTOSO", { { "voiceMode", vmode::legato }, { "osc2Wave", wave::square }, { "osc2Semi", 12.0f }, { "oscMix", 0.3f },
                         { "lfoPitch", 0.1f }, { "lfoRate", 5.5f }, { "glide", 0.05f }, { "chorus", 0.4f },
                         { "delayMix", 0.3f }, { "delayTime", 0.4f }, { "lpCutoff", 4000.0f }, { "resonance", 0.2f }, { "volume", -5.0f } } },
        { "TECLAS PERC", { { "osc1Wave", wave::square }, { "subLevel", 0.4f }, { "lpCutoff", 2000.0f }, { "resonance", 0.25f },
                           { "filterEnv", 0.4f }, { "fDecay", 0.3f }, { "fSustain", 0.1f },
                           { "aDecay", 0.6f }, { "aSustain", 0.2f }, { "aRelease", 0.3f }, { "chorus", 0.5f }, { "volume", -8.0f } } },
    };

#elif GORGE_MODEL == 101
    // ------------------------------------------------------------------ 01W
    m.shortName = "01W";
    m.tagline   = "DIGITAL WAVE STATION  -  FM / WAVESHAPE";
    m.maxVoices = 16;
    m.analog    = 0.0f;
    m.nonlinearFilter = false;
    m.accent     = Colour (0xfff878f8);
    m.accentDark = Colour (0xff9800b0);
    m.presets = {
        { "E.PIANO 01", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine }, { "fmAmount", 0.45f }, { "fmEnv", 1.0f },
                          { "lpCutoff", 12000.0f }, { "resonance", 0.0f }, { "keyTrack", 0.0f },
                          { "fAttack", 0.001f }, { "fDecay", 1.2f }, { "fSustain", 0.1f }, { "fRelease", 0.5f },
                          { "aAttack", 0.001f }, { "aDecay", 3.5f }, { "aSustain", 0.0f }, { "aRelease", 0.5f },
                          { "chorus", 0.35f }, { "reverb", 0.25f }, { "velSens", 0.8f }, { "volume", -4.0f } } },
        { "CORO", { { "osc2Fine", 10.0f }, { "oscMix", 0.5f }, { "lpCutoff", 1500.0f }, { "resonance", 0.2f }, { "hpCutoff", 150.0f },
                    { "lfoPitch", 0.08f }, { "lfoRate", 5.0f }, { "lpSlope", 1.0f },
                    { "aAttack", 0.4f }, { "aDecay", 1.0f }, { "aSustain", 0.85f }, { "aRelease", 1.5f },
                    { "chorus", 0.65f }, { "reverb", 0.55f }, { "volume", -7.0f } } },
        { "CAMPANA DIGI", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine }, { "osc2Semi", 21.0f }, { "osc2Fine", 50.0f },
                            { "fmAmount", 0.7f }, { "fmEnv", 0.8f }, { "lpCutoff", 14000.0f }, { "keyTrack", 0.0f },
                            { "fDecay", 1.2f }, { "fSustain", 0.0f },
                            { "aAttack", 0.001f }, { "aDecay", 2.5f }, { "aSustain", 0.0f }, { "aRelease", 2.0f },
                            { "reverb", 0.45f }, { "delayMix", 0.2f }, { "delayTime", 0.5f }, { "volume", -6.0f } } },
        { "BAJO WAVESHAPE", { { "voiceMode", vmode::mono }, { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine },
                              { "fmAmount", 0.75f }, { "fmEnv", 0.5f }, { "fAttack", 0.001f }, { "fDecay", 0.3f }, { "fSustain", 0.3f },
                              { "lpCutoff", 2500.0f }, { "subLevel", 0.3f }, { "drive", 0.3f },
                              { "aSustain", 0.9f }, { "aRelease", 0.08f }, { "volume", -1.0f } } },
        { "NOVENTA PAD", { { "osc2Wave", wave::triangle }, { "osc2Semi", 12.0f }, { "oscMix", 0.3f }, { "lpCutoff", 2800.0f },
                           { "resonance", 0.1f }, { "aAttack", 0.9f }, { "aDecay", 1.0f }, { "aSustain", 0.9f }, { "aRelease", 2.5f },
                           { "lfoFilter", 0.15f }, { "lfoRate", 0.2f }, { "chorus", 0.5f }, { "reverb", 0.6f }, { "volume", -8.0f } } },
        { "ETNICO", { { "osc1Wave", wave::sine }, { "osc2Wave", wave::sine }, { "osc2Semi", 12.0f }, { "fmAmount", 0.5f }, { "fmEnv", 1.0f },
                      { "fDecay", 0.5f }, { "fSustain", 0.0f }, { "aAttack", 0.001f }, { "aDecay", 0.7f }, { "aSustain", 0.0f },
                      { "aRelease", 0.3f }, { "delayMix", 0.25f }, { "delayTime", 0.3f }, { "reverb", 0.3f }, { "volume", -5.0f } } },
        { "LEAD 01", { { "voiceMode", vmode::legato }, { "osc1Wave", wave::square }, { "osc2Fine", -8.0f }, { "oscMix", 0.5f },
                       { "lpCutoff", 3000.0f }, { "resonance", 0.3f }, { "filterEnv", 0.2f }, { "glide", 0.04f },
                       { "lfoPitch", 0.09f }, { "lfoRate", 5.5f }, { "delayMix", 0.3f }, { "delayTime", 0.35f }, { "volume", -6.0f } } },
        { "SINE KEYS", { { "osc1Wave", wave::sine }, { "subLevel", 0.25f }, { "aDecay", 1.2f }, { "aSustain", 0.5f }, { "aRelease", 0.4f },
                         { "chorus", 0.3f }, { "reverb", 0.2f }, { "volume", -4.0f } } },
    };
#else
 #error "GORGE_MODEL desconocido"
#endif

    return m;
}
} // namespace

const ModelInfo& getModel()
{
    static const ModelInfo model = makeModel();
    return model;
}
} // namespace gorge
