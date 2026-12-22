#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "VoiceChainDSP.h"

class LaMusicaEsDeRuzVocalProcessor : public juce::AudioProcessor
{
public:
    LaMusicaEsDeRuzVocalProcessor();
    ~LaMusicaEsDeRuzVocalProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LaMusicaEsDeRuzVocal"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::atomic<float> vuDb { -90.0f };   // nivel RMS de salida (dBFS) para el medidor VU

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static const juce::StringArray& programNames();

private:
    vc::Chain chain;
    int currentProgram = 0;
    std::vector<float> monoScratch;

    void setParam (const char* id, float plainValue);
    float get (const char* id) const;
    vc::Params readParams() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaMusicaEsDeRuzVocalProcessor)
};
