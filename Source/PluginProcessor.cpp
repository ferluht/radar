#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout VerbProcessor::makeLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "ir", 1 }, "Impulse",
                 StringArray { "Dubna", "Naro-Fominsk" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 },   "Mix",       NormalisableRange<float> (0.f, 1.f), 0.35f));
    return { p.begin(), p.end() };
}

VerbProcessor::VerbProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", makeLayout())
{
    pIR = apvts.getRawParameterValue ("ir"); pMix = apvts.getRawParameterValue ("mix");

    juce::AudioFormatManager fm; fm.registerBasicFormats();
    const void* datas[2] { BinaryData::impulse_dubna_wav, BinaryData::impulse_narofominsk_wav };
    const int sizes[2] { BinaryData::impulse_dubna_wavSize, BinaryData::impulse_narofominsk_wavSize };
    for (int k = 0; k < 2; ++k)
    {
        std::unique_ptr<juce::AudioFormatReader> r { fm.createReaderFor (std::make_unique<juce::MemoryInputStream> (datas[k], (size_t) sizes[k], false)) };
        if (r == nullptr) continue;
        auto& ir = irOriginal[k];
        ir.setSize ((int) r->numChannels, (int) r->lengthInSamples);
        r->read (&ir, 0, (int) r->lengthInSamples, 0, true, true);
        irRate = r->sampleRate;
        irSeconds[k] = (double) r->lengthInSamples / irRate;
        const int n = ir.getNumSamples();
        const int per = juce::jmax (1, n / kEnvBins);
        float mx = 1e-9f;
        for (int bI = 0; bI < kEnvBins; ++bI)
        {
            double e = 0;
            for (int i = bI * per; i < juce::jmin (n, (bI + 1) * per); ++i)
                for (int c = 0; c < ir.getNumChannels(); ++c) { float v = ir.getSample (c, i); e += v * v; }
            irEnvDb[k][bI] = (float) e; mx = juce::jmax (mx, (float) e);
        }
        for (auto& v : irEnvDb[k]) v = juce::jlimit (-60.f, 0.f, 10.f * std::log10 (juce::jmax (v, 1e-12f) / mx));
    }
    rebuildIR();
    startTimer (80);
}

void VerbProcessor::rebuildIR()
{
    const int which = juce::jlimit (0, 1, (int) *pIR);
    const auto& ir = irOriginal[which];
    if (ir.getNumSamples() == 0) return;
    juce::AudioBuffer<float> b (ir);                       // the recording as it is: left -> left, right -> right
    // loudness match: unit L2 energy per channel (one common gain, so the L/R balance is kept) -> wet RMS ~ input RMS for noise
    double e = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i) { const double v = b.getSample (c, i); e += v * v; }
    e /= juce::jmax (1, b.getNumChannels());
    if (e > 1e-20) b.applyGain ((float) (1.0 / std::sqrt (e)));
    conv.loadImpulseResponse (std::move (b), irRate, juce::dsp::Convolution::Stereo::yes,
                              juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
    loadedIR = which;
}

void VerbProcessor::timerCallback()
{
    if ((int) *pIR != loadedIR) rebuildIR();
}

bool VerbProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void VerbProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 2 };
    conv.prepare (spec);
    mixer.prepare (spec); mixer.setMixingRule (juce::dsp::DryWetMixingRule::balanced);
}

void VerbProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    juce::dsp::AudioBlock<float> block (buf);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    inLevel = buf.getMagnitude (0, n);
    mixer.setWetMixProportion (*pMix);
    mixer.pushDrySamples (block);

    conv.process (ctx);
    wetLevel = buf.getMagnitude (0, n);
    mixer.mixWetSamples (block);
}

void VerbProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}
void VerbProcessor::setStateInformation (const void* d, int sz)
{
    if (auto xml = getXmlFromBinary (d, sz)) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* VerbProcessor::createEditor() { return new VerbEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VerbProcessor(); }
