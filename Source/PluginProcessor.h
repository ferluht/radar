#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

class VerbProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    VerbProcessor();
    ~VerbProcessor() override { stopTimer(); }

    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Naro-Fominsk Verb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 7.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    juce::AudioProcessorValueTreeState apvts;

    // for the visualisation
    std::atomic<float> inLevel { 0.f }, wetLevel { 0.f };
    static constexpr int kEnvBins = 320;
    float irEnvDb[2][kEnvBins] {};       // 0 .. -60 dB, per bin of each full IR
    double irSeconds[2] { 6.05, 6.66 };
    static constexpr int kNumIRs = 2;
    int currentIR() const { return (int) *pIR; }

private:
    void timerCallback() override;
    void rebuildIR (float decaySeconds);

    juce::AudioBuffer<float> irOriginal[2];
    int loadedIR = -1;
    double irRate = 48000.0;
    float loadedDecay = -1.f;

    juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 512 } };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> predelay { 48000 };
    juce::dsp::StateVariableTPTFilter<float> hp, lp;
    juce::dsp::DryWetMixer<float> mixer;
    juce::AudioBuffer<float> wetCopy;
    juce::SmoothedValue<float> widthSm;
    double sampleRate = 48000.0;

    std::atomic<float>* pIR; std::atomic<float>* pMix; std::atomic<float>* pPre; std::atomic<float>* pDecay;
    std::atomic<float>* pLow; std::atomic<float>* pHigh; std::atomic<float>* pWidth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerbProcessor)
};
