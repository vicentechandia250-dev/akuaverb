#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using Range = juce::NormalisableRange<float>;
using Attr  = juce::AudioParameterFloatAttributes;

std::unique_ptr<juce::AudioParameterFloat> makeParam (const char* id, const char* name,
                                                      Range range, float def, const char* unit)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def,
                                                        Attr().withLabel (unit));
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout AkuaverbAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeParam ("predelay",  "Pre-delay", Range (0.0f, 200.0f, 0.1f, 0.5f),      20.0f,    "ms"));
    layout.add (makeParam ("size",      "Size",      Range (50.0f, 200.0f, 1.0f),           100.0f,   "%"));
    layout.add (makeParam ("decay",     "Decay",     Range (0.2f, 20.0f, 0.01f, 0.4f),      2.5f,     "s"));
    layout.add (makeParam ("damping",   "Damping",   Range (1000.0f, 20000.0f, 1.0f, 0.4f), 8000.0f,  "Hz"));
    layout.add (makeParam ("lowcut",    "Low Cut",   Range (20.0f, 1000.0f, 1.0f, 0.4f),    80.0f,    "Hz"));
    layout.add (makeParam ("mod",       "Mod",       Range (0.0f, 100.0f, 1.0f),            30.0f,    "%"));
    layout.add (makeParam ("diffusion", "Diffusion", Range (0.0f, 100.0f, 1.0f),            70.0f,    "%"));
    layout.add (makeParam ("width",     "Width",     Range (0.0f, 100.0f, 1.0f),            100.0f,   "%"));
    layout.add (makeParam ("mix",       "Mix",       Range (0.0f, 100.0f, 1.0f),            30.0f,    "%"));
    return layout;
}

AkuaverbAudioProcessor::AkuaverbAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pPredelay = apvts.getRawParameterValue ("predelay");
    pSize     = apvts.getRawParameterValue ("size");
    pDecay    = apvts.getRawParameterValue ("decay");
    pDamp     = apvts.getRawParameterValue ("damping");
    pLowCut   = apvts.getRawParameterValue ("lowcut");
    pMod      = apvts.getRawParameterValue ("mod");
    pDiff     = apvts.getRawParameterValue ("diffusion");
    pWidth    = apvts.getRawParameterValue ("width");
    pMix      = apvts.getRawParameterValue ("mix");
}

void AkuaverbAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    reverb.prepare (sampleRate);
    scratch.assign ((size_t) juce::jmax (samplesPerBlock, 1), 0.0f);
}

bool AkuaverbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

double AkuaverbAudioProcessor::getTailLengthSeconds() const
{
    return (double) pDecay->load() + (double) pPredelay->load() * 0.001 + 0.5;
}

void AkuaverbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    akua::Params p;
    p.predelayMs = pPredelay->load();
    p.size       = pSize->load()  * 0.01f;
    p.decaySec   = pDecay->load();
    p.dampHz     = pDamp->load();
    p.lowCutHz   = pLowCut->load();
    p.mod        = pMod->load()   * 0.01f;
    p.diffusion  = pDiff->load()  * 0.01f;
    p.width      = pWidth->load() * 0.01f;
    p.mix        = pMix->load()   * 0.01f;
    reverb.setParams (p);

    float* l = buffer.getWritePointer (0);
    if (buffer.getNumChannels() > 1)
    {
        float* r = buffer.getWritePointer (1);
        reverb.process (l, r, l, r, numSamples);
    }
    else
    {
        // Pista mono: se usa L como entrada de ambos canales y se descarta la salida R
        if ((int) scratch.size() < numSamples)
            scratch.resize ((size_t) numSamples);
        reverb.process (l, l, l, scratch.data(), numSamples);
    }
}

juce::AudioProcessorEditor* AkuaverbAudioProcessor::createEditor()
{
    return new AkuaverbAudioProcessorEditor (*this);
}

void AkuaverbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AkuaverbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AkuaverbAudioProcessor();
}
