#include "PluginEditor.h"

namespace
{
const juce::Colour kDeep  { 0xff062a3a };
const juce::Colour kMid   { 0xff0b5c75 };
const juce::Colour kAqua  { 0xff3fe0d0 };
const juce::Colour kFoam  { 0xffd9fbff };
} // namespace

AkuaverbAudioProcessorEditor::AkuaverbAudioProcessorEditor (AkuaverbAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    addKnob (predelay,  "predelay",  "PRE-DELAY", " ms", 1);
    addKnob (size,      "size",      "SIZE",      " %",  0);
    addKnob (decay,     "decay",     "DECAY",     " s",  2);
    addKnob (damping,   "damping",   "DAMPING",   " Hz", 0);
    addKnob (lowcut,    "lowcut",    "LOW CUT",   " Hz", 0);
    addKnob (mod,       "mod",       "MOD",       " %",  0);
    addKnob (diffusion, "diffusion", "DIFFUSION", " %",  0);
    addKnob (width,     "width",     "WIDTH",     " %",  0);
    addKnob (mix,       "mix",       "MIX",       " %",  0);

    setSize (620, 380);
}

void AkuaverbAudioProcessorEditor::addKnob (Knob& k, const juce::String& paramId, const juce::String& text,
                                            const juce::String& suffix, int decimals)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
    k.slider.setTextValueSuffix (suffix);
    k.slider.setNumDecimalPlacesToDisplay (decimals);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, kAqua);
    k.slider.setColour (juce::Slider::rotarySliderOutlineColourId, kMid);
    k.slider.setColour (juce::Slider::thumbColourId, kFoam);
    k.slider.setColour (juce::Slider::textBoxTextColourId, kFoam);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, kAqua);
    k.label.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k.slider);
}

void AkuaverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (kMid, 0.0f, 0.0f, kDeep, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Ondas decorativas
    g.setColour (kAqua.withAlpha (0.08f));
    for (int row = 0; row < 5; ++row)
    {
        juce::Path wave;
        const float y0 = 60.0f + (float) row * 14.0f;
        wave.startNewSubPath (0.0f, y0);
        for (float x = 0.0f; x <= (float) getWidth(); x += 4.0f)
            wave.lineTo (x, y0 + 5.0f * std::sin (x * 0.03f + (float) row));
        g.strokePath (wave, juce::PathStrokeType (1.5f));
    }

    g.setColour (kFoam);
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    g.drawText ("AKUAVERB", 24, 14, 300, 36, juce::Justification::centredLeft);
    g.setColour (kAqua);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("FDN reverb", 26, 46, 200, 16, juce::Justification::centredLeft);
}

void AkuaverbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (92).reduced (16, 8);
    auto placeRow = [] (juce::Rectangle<int> row, std::initializer_list<Knob*> knobs)
    {
        const int w = row.getWidth() / (int) knobs.size();
        for (auto* k : knobs)
        {
            auto cell = row.removeFromLeft (w);
            k->label.setBounds (cell.removeFromTop (16));
            k->slider.setBounds (cell);
        }
    };

    const int rowH = area.getHeight() / 2;
    placeRow (area.removeFromTop (rowH), { &predelay, &size, &decay, &damping, &lowcut });
    placeRow (area, { &mod, &diffusion, &width, &mix });
}
