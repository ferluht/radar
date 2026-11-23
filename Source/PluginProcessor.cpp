#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout VerbProcessor::makeLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto fl = [] (float a, float b, float skew) { NormalisableRange<float> r (a, b); r.setSkewForCentre (skew); return r; };
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "ir", 1 }, "Impulse",
                 StringArray { "Dubna", "Naro-Fominsk" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 },   "Mix",       NormalisableRange<float> (0.f, 1.f), 0.35f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "pre", 1 },   "Pre-delay", fl (0.f, 250.f, 40.f), 0.f,
                 AudioParameterFloatAttributes().withLabel ("ms")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay",     fl (0.3f, 6.6f, 2.0f), 6.6f,
                 AudioParameterFloatAttributes().withLabel ("s")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "low", 1 },   "Low cut",   fl (20.f, 1000.f, 150.f), 20.f,
                 AudioParameterFloatAttributes().withLabel ("Hz")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "high", 1 },  "High cut",  fl (1000.f, 20000.f, 6000.f), 20000.f,
                 AudioParameterFloatAttributes().withLabel ("Hz")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width",     NormalisableRange<float> (0.f, 2.f), 1.f));
    return { p.begin(), p.end() };
}

VerbProcessor::VerbProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", makeLayout())
{
    pIR = apvts.getRawParameterValue ("ir"); pMix = apvts.getRawParameterValue ("mix");   pPre = apvts.getRawParameterValue ("pre");
    pDecay = apvts.getRawParameterValue ("decay"); pLow = apvts.getRawParameterValue ("low");
    pHigh = apvts.getRawParameterValue ("high"); pWidth = apvts.getRawParameterValue ("width");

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
    rebuildIR (*pDecay);
    startTimer (80);
}

void VerbProcessor::rebuildIR (float decay)
{
    const int which = juce::jlimit (0, 1, (int) *pIR);
    auto& irOriginal = this->irOriginal[which];
    if (irOriginal.getNumSamples() == 0) return;
    const int full = irOriginal.getNumSamples();
    const int len = juce::jlimit (1024, full, (int) (decay * irRate));
    juce::AudioBuffer<float> b (irOriginal.getNumChannels(), len);
    const int fade = juce::jmin (len / 2, (int) (0.25 * irRate)) ;
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        b.copyFrom (c, 0, irOriginal, c, 0, len);
        if (len < full)
            for (int i = 0; i < fade; ++i)
                b.getWritePointer (c)[len - fade + i] *= 0.5f * (1.f + std::cos (juce::MathConstants<float>::pi * (float) i / (float) fade));
    }
    conv.loadImpulseResponse (std::move (b), irRate, juce::dsp::Convolution::Stereo::yes,
                              juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::yes);
    loadedDecay = decay; loadedIR = which;
}

void VerbProcessor::timerCallback()
{
    const float d = *pDecay;
    if (std::abs (d - loadedDecay) > 0.02f || (int) *pIR != loadedIR) rebuildIR (d);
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
    predelay.setMaximumDelayInSamples ((int) (0.26 * sr)); predelay.prepare (spec);
    hp.prepare (spec); hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    lp.prepare (spec); lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    mixer.prepare (spec); mixer.setMixingRule (juce::dsp::DryWetMixingRule::balanced);
    widthSm.reset (sr, 0.05); widthSm.setCurrentAndTargetValue (*pWidth);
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

    predelay.setDelay ((float) (*pPre * 0.001 * sampleRate));
    predelay.process (ctx);
    conv.process (ctx);

    hp.setCutoffFrequency (*pLow); lp.setCutoffFrequency (*pHigh);
    hp.process (ctx); lp.process (ctx);

    if (buf.getNumChannels() >= 2)
    {
        widthSm.setTargetValue (*pWidth);
        auto* l = buf.getWritePointer (0); auto* r = buf.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float w = widthSm.getNextValue();
            const float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]) * w;
            l[i] = m + s; r[i] = m - s;
        }
    }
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
