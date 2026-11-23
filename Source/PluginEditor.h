#pragma once
#include "PluginProcessor.h"
#include "Canvas.h"

class BlueprintLnF : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
};

class VerbEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VerbEditor (VerbProcessor&);
    ~VerbEditor() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void drawPicture (int which);
    void drawSphereDubna (int HOR);
    void drawBuilding (int HOR);

    static constexpr int kW = 320, kH = 176, kScale = 2, kStrip = 64;

    VerbProcessor& proc;
    BlueprintLnF lnf;
    Canvas cv { kW, kH };

    struct Knob { juce::Slider s; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; juce::String name; };
    Knob knobs[1];

    // animation state (frame counted, like on the device)
    int cloud_frame = 0, ring_cd = 0, door_open = 0;
    struct Ring { bool alive = false; float r = 0, life = 0; } rings[6];
    bool plane_alive = false; int plane_cd = 90, plane_type = 0, plane_dir = 1; uint32_t plane_seed = 1; float plane_x = 0, plane_y = 0, plane_sc = 1, plane_speed = 1;
    int uaz_phase = 0, uaz_cd = 150, uaz_dir = 1, uaz_t = 0, uaz_in = 0, uaz_out = 0; uint32_t uaz_seed = 1; float uaz_x = 0, uaz_v = 0;
    struct Soldier { bool alive = false; float x = 0; int t = 0; } sol[3];

    juce::Rectangle<int> nameRect[2];
    juce::Image up;   // canvas upscaled by an integer to the real pixel size of the screen (crisp on Retina too)
    int upFactor = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerbEditor)
};
