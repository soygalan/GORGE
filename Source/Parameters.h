#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace gorge
{
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Cuántos pasos de semicorchea etc. dura cada opción de "arpRate", en negras
double arpRateToBeats (int index);
}
