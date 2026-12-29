#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalEqProcessor::VocalEqProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inGain  = apvts.getRawParameterValue ("inputGain");
    outGain = apvts.getRawParameterValue ("outputGain");
    bypass  = apvts.getRawParameterValue ("bypass");
    mode    = apvts.getRawParameterValue ("channelMode");
}

juce::AudioProcessorValueTreeState::ParameterLayout VocalEqProcessor::createLayout()
{
    using namespace juce;
    const NormalisableRange<float> gain (-12.0f, 12.0f, 0.1f);
    const auto db = AudioParameterFloatAttributes().withLabel ("dB");
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "inputGain", 1 }, "Input Gain", gain, 0.0f, db));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "outputGain", 1 }, "Output Gain", gain, 0.0f, db));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "channelMode", 1 }, "Channel Mode",
             StringArray { "Stereo", "Mono (L+R)/2", "Mono Left", "Mono Right" }, 0));
    return l;
}

bool VocalEqProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == stereo)) || (in == stereo && out == stereo);
}

void VocalEqProcessor::setTargets (bool immediately)
{
    // Rows: outL = m0*L + m1*R, outR = m2*L + m3*R. No mode can raise the peak level.
    static constexpr float table[4][4] = { { 1, 0, 0, 1 }, { .5f, .5f, .5f, .5f }, { 1, 0, 1, 0 }, { 0, 1, 0, 1 } };
    const int m = juce::jlimit (0, 3, juce::roundToInt (mode->load()));

    auto set = [immediately] (juce::SmoothedValue<float>& s, float v)
    {
        if (immediately) s.setCurrentAndTargetValue (v); else s.setTargetValue (v);
    };

    for (int i = 0; i < 4; ++i) set (matrix[i], table[m][i]);
    set (inSm,  juce::Decibels::decibelsToGain (inGain->load()));
    set (outSm, juce::Decibels::decibelsToGain (outGain->load()));
    set (activeSm, bypass->load() > 0.5f ? 0.0f : 1.0f);
}

void VocalEqProcessor::prepareToPlay (double sampleRate, int)
{
    for (auto* s : { &inSm, &outSm, &activeSm, &matrix[0], &matrix[1], &matrix[2], &matrix[3] })
        s->reset (sampleRate, 0.02);
    setTargets (true);
}

void VocalEqProcessor::pushPeak (std::atomic<float>& a, float v)
{
    auto old = a.load();
    while (v > old && ! a.compare_exchange_weak (old, v)) {}
}

void VocalEqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (numIn == 0 || numOut == 0 || n == 0) return;

    setTargets (false);
    auto* l = buffer.getWritePointer (0);
    auto* r = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    float peakIn[2] {}, peakOut[2] {};

    for (int i = 0; i < n; ++i)
    {
        const float dryL = l[i];
        const float dryR = (numIn > 1 && r != nullptr) ? r[i] : dryL;

        const float g = inSm.getNextValue();
        const float xL = dryL * g, xR = dryR * g;
        peakIn[0] = juce::jmax (peakIn[0], std::abs (xL));
        peakIn[1] = juce::jmax (peakIn[1], std::abs (xR));

        float m[4];
        for (int k = 0; k < 4; ++k) m[k] = matrix[k].getNextValue();

        const float og = outSm.getNextValue();
        const float wetL = (m[0] * xL + m[1] * xR) * og;
        const float wetR = (m[2] * xL + m[3] * xR) * og;

        const float a = activeSm.getNextValue();   // click-free bypass
        const float yL = dryL + a * (wetL - dryL);
        const float yR = dryR + a * (wetR - dryR);

        l[i] = yL;
        if (r != nullptr) r[i] = yR;
        peakOut[0] = juce::jmax (peakOut[0], std::abs (yL));
        peakOut[1] = juce::jmax (peakOut[1], std::abs (r != nullptr ? yR : yL));
    }

    for (int c = 0; c < 2; ++c)
    {
        pushPeak (inputPeak[c], peakIn[c]);
        pushPeak (outputPeak[c], peakOut[c]);
    }
}

void VocalEqProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void VocalEqProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* VocalEqProcessor::createEditor() { return new VocalEqEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalEqProcessor(); }
