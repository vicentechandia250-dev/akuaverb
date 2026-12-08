#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class AkuaverbAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AkuaverbAudioProcessorEditor (AkuaverbAudioProcessor&);
    ~AkuaverbAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addKnob (Knob& k, const juce::String& paramId, const juce::String& text,
                  const juce::String& suffix, int decimals);

    AkuaverbAudioProcessor& processor;
    Knob predelay, size, decay, damping, lowcut, mod, diffusion, width, mix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AkuaverbAudioProcessorEditor)
};
