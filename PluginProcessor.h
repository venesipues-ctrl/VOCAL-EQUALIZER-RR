#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class VocalEqProcessor : public juce::AudioProcessor
{
public:
    VocalEqProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VOCAL-EQUALIZER-RR"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Peak values since the last GUI read: 0 = L, 1 = R
    std::atomic<float> inputPeak[2] {}, outputPeak[2] {};

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static void pushPeak (std::atomic<float>&, float);

    std::atomic<float>* inGain;
    std::atomic<float>* outGain;
    std::atomic<float>* bypass;
    std::atomic<float>* mode;

    juce::SmoothedValue<float> inSm, outSm, activeSm, matrix[4];
    void setTargets (bool immediately);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalEqProcessor)
};
