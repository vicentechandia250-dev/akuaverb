#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "AkuaverbDSP.h"

class AkuaverbAudioProcessor : public juce::AudioProcessor
{
public:
    AkuaverbAudioProcessor();
    ~AkuaverbAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Akuaverb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

private:
    akua::Akuaverb reverb;
    std::vector<float> scratch;

    std::atomic<float>* pPredelay = nullptr;
    std::atomic<float>* pSize     = nullptr;
    std::atomic<float>* pDecay    = nullptr;
    std::atomic<float>* pDamp     = nullptr;
    std::atomic<float>* pLowCut   = nullptr;
    std::atomic<float>* pMod      = nullptr;
    std::atomic<float>* pDiff     = nullptr;
    std::atomic<float>* pWidth    = nullptr;
    std::atomic<float>* pMix      = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AkuaverbAudioProcessor)
};
