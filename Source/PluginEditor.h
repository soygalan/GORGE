#pragma once

#include "PluginProcessor.h"
#include "UI/Widgets.h"

class GorgeMainPanel;

class GorgeAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int designW = 1040, designH = 600;

    explicit GorgeAudioProcessorEditor (GorgeAudioProcessor&);
    ~GorgeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType) override;
    void visibilityChanged() override;

private:
    void timerCallback() override;

    GorgeAudioProcessor& proc;
    std::unique_ptr<GorgeMainPanel> panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GorgeAudioProcessorEditor)
};
