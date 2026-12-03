#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <utility>
#include <vector>

// GORGE_MODEL lo define CMake para cada plugin:
//   1   -> GORGE M1      (workstation digital, 16 voces)
//   20  -> GORGE MS-20   (monofónico analógico, filtro sucio HP + LP)
//   6   -> GORGE POLY-6  (polifónico analógico de 6 voces, ensemble)
//   101 -> GORGE 01W     (digital wave station, FM / waveshaping)
#ifndef GORGE_MODEL
 #define GORGE_MODEL 1
#endif

namespace gorge
{
// Índices de las listas de opciones (tienen que coincidir con Parameters.cpp)
namespace wave   { enum { saw = 0, square, triangle, sine, noise }; }
namespace lfoWv  { enum { triangle = 0, saw, square, sampleHold }; }
namespace vmode  { enum { poly = 0, mono, legato }; }
namespace arpMd  { enum { up = 0, down, upDown, random, order }; }
namespace arpRt  { enum { quarter = 0, eighth, eighthT, sixteenth, sixteenthT, thirtySecond }; }

struct Preset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values; // id de parámetro -> valor real
};

struct ModelInfo
{
    juce::String shortName;   // "M1", "MS-20"...
    juce::String tagline;     // texto chico debajo del logo
    int   maxVoices = 16;
    float analog    = 0.0f;   // 0 = digital estable, 1 = deriva analógica
    bool  nonlinearFilter = false;
    juce::Colour accent, accentDark;
    std::vector<Preset> presets;
};

const ModelInfo& getModel();
}
