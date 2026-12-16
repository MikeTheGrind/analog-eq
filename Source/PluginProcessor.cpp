#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::StringArray bandIDs { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
}

AnalogEQAudioProcessor::AnalogEQAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ANALOG_EQ_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AnalogEQAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back(std::make_unique<AudioParameterBool>("ANALOG", "Analog Character", true));
    params.push_back(std::make_unique<AudioParameterFloat>("DRIVE", "Drive", NormalisableRange<float>(0.0f, 100.0f, 0.1f), 8.0f));
    params.push_back(std::make_unique<AudioParameterFloat>("SATURATION", "Saturation", NormalisableRange<float>(0.0f, 100.0f, 0.1f), 12.0f));
    params.push_back(std::make_unique<AudioParameterFloat>("OUTPUT", "Output", NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f));

    struct Defaults { float freq, gain, q; };
    const Defaults defaults[] {
        { 35.0f, 0.0f, 0.707f }, { 110.0f, 2.0f, 0.8f },
        { 320.0f, 0.0f, 1.0f }, { 1800.0f, 0.0f, 1.0f },
        { 4800.0f, 0.0f, 1.0f }, { 12000.0f, 1.5f, 0.707f },
        { 19000.0f, 0.0f, 0.707f }
    };

    for (int i = 0; i < bandIDs.size(); ++i)
    {
        const auto id = bandIDs[i];
        params.push_back(std::make_unique<AudioParameterBool>(id + "ON", id + " On", true));
        params.push_back(std::make_unique<AudioParameterFloat>(id + "FREQ", id + " Frequency",
            NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), defaults[i].freq));
        params.push_back(std::make_unique<AudioParameterFloat>(id + "GAIN", id + " Gain",
            NormalisableRange<float>(-18.0f, 18.0f, 0.1f), defaults[i].gain));
        params.push_back(std::make_unique<AudioParameterFloat>(id + "Q", id + " Q",
            NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f), defaults[i].q));
    }

    return { params.begin(), params.end() };
}

float AnalogEQAudioProcessor::value(const juce::String& id) const
{
    if (auto* p = parameters.getRawParameterValue(id))
        return p->load();
    return 0.0f;
}

bool AnalogEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono()
                            || input == juce::AudioChannelSet::stereo());
}

void AnalogEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    for (auto& filter : filters)
        filter.prepare(spec);

    updateFilters();
}

void AnalogEQAudioProcessor::releaseResources()
{
}

void AnalogEQAudioProcessor::updateFilters()
{
    if (spec.sampleRate <= 0.0)
        return;

    const auto sr = spec.sampleRate;
    *filters[0].state = *Coefficients::makeHighPass(sr, value("HPFFREQ"), 0.707f);
    *filters[1].state = *Coefficients::makeLowShelf(sr, value("LOWFREQ"), value("LOWQ"),
        juce::Decibels::decibelsToGain(value("LOWGAIN")));
    *filters[2].state = *Coefficients::makePeakFilter(sr, value("LOWMIDFREQ"), value("LOWMIDQ"),
        juce::Decibels::decibelsToGain(value("LOWMIDGAIN")));
    *filters[3].state = *Coefficients::makePeakFilter(sr, value("MIDFREQ"), value("MIDQ"),
        juce::Decibels::decibelsToGain(value("MIDGAIN")));
    *filters[4].state = *Coefficients::makePeakFilter(sr, value("HIGHMIDFREQ"), value("HIGHMIDQ"),
        juce::Decibels::decibelsToGain(value("HIGHMIDGAIN")));
    *filters[5].state = *Coefficients::makeHighShelf(sr, value("HIGHFREQ"), value("HIGHQ"),
        juce::Decibels::decibelsToGain(value("HIGHGAIN")));
    *filters[6].state = *Coefficients::makeLowPass(sr, value("LPFFREQ"), 0.707f);
}

void AnalogEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    updateFilters();
    juce::dsp::AudioBlock<float> block(buffer);

    for (size_t i = 0; i < filters.size(); ++i)
    {
        if (value(bandIDs[(int)i] + "ON") >= 0.5f)
        {
            juce::dsp::ProcessContextReplacing<float> context(block);
            filters[i].process(context);
        }
        else
        {
            filters[i].reset();
        }
    }

    const float outputGain = juce::Decibels::decibelsToGain(value("OUTPUT"));
    const float drive = value("DRIVE") * 0.01f;
    const float saturation = value("SATURATION") * 0.01f;
    const bool analog = value("ANALOG") >= 0.5f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float x = samples[sample] * outputGain;
            if (analog)
            {
                const float amount = 1.0f + drive * 2.0f + saturation;
                x = std::tanh(x * amount) / std::tanh(amount);
            }
            samples[sample] = x;
        }
    }
}

void AnalogEQAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destination);
}

void AnalogEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* AnalogEQAudioProcessor::createEditor()
{
    return new AnalogEQAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AnalogEQAudioProcessor();
}
