#pragma once
#include "PluginProcessor.h"
#include "Plate.h"

class VerbEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VerbEditor (VerbProcessor&);
    ~VerbEditor() override = default;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    VerbProcessor& proc;
    juce::Rectangle<int> nameRect[2];
    juce::Image plate;                    // the static drawing, cached at the real pixel size of the screen
    int plateIR = -1; float plateScale = 0.f;

    struct Ring { bool alive = false; float r = 0, life = 0; } rings[6];
    int ringCd = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerbEditor)
};
