#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::StringArray bandIDs { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
constexpr int fftHopSize = AnalogEQAudioProcessor::fftSize / 2;
}

AnalogEQAudioProcessor::AnalogEQAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ANALOG_EQ_STATE", createParameterLayout())
{
    for (auto& sample : inputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);
    for (auto& sample : outputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);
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
        return p->load(std::memory_order_relaxed);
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

    analyzerInputBuffer.setSize(1, samplesPerBlock, false, true, true);
    analyzerPostEQBuffer.setSize(1, samplesPerBlock, false, true, true);
    inputFifo.fill(0.0f);
    outputFifo.fill(0.0f);
    analyzerWritePosition = 0;
    analyzerSamplesSinceFFT = 0;
    for (auto& sample : inputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);
    for (auto& sample : outputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);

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
    const auto maxFrequency = static_cast<float>(sr * 0.45);
    const auto safeFrequency = [maxFrequency](float frequency)
    {
        return juce::jlimit(10.0f, maxFrequency, frequency);
    };

    *filters[0].state = *Coefficients::makeHighPass(sr, safeFrequency(value("HPFFREQ")), 0.707f);
    *filters[1].state = *Coefficients::makeLowShelf(sr, safeFrequency(value("LOWFREQ")), value("LOWQ"),
        juce::Decibels::decibelsToGain(value("LOWGAIN")));
    *filters[2].state = *Coefficients::makePeakFilter(sr, safeFrequency(value("LOWMIDFREQ")), value("LOWMIDQ"),
        juce::Decibels::decibelsToGain(value("LOWMIDGAIN")));
    *filters[3].state = *Coefficients::makePeakFilter(sr, safeFrequency(value("MIDFREQ")), value("MIDQ"),
        juce::Decibels::decibelsToGain(value("MIDGAIN")));
    *filters[4].state = *Coefficients::makePeakFilter(sr, safeFrequency(value("HIGHMIDFREQ")), value("HIGHMIDQ"),
        juce::Decibels::decibelsToGain(value("HIGHMIDGAIN")));
    *filters[5].state = *Coefficients::makeHighShelf(sr, safeFrequency(value("HIGHFREQ")), value("HIGHQ"),
        juce::Decibels::decibelsToGain(value("HIGHGAIN")));
    *filters[6].state = *Coefficients::makeLowPass(sr, safeFrequency(value("LPFFREQ")), 0.707f);
}

void AnalogEQAudioProcessor::calculateEQResponse(const double* frequenciesHz,
                                                  double* responseDb,
                                                  size_t numPoints) const
{
    if (responseDb == nullptr || frequenciesHz == nullptr || numPoints == 0)
        return;

    std::fill(responseDb, responseDb + numPoints, 0.0);
    const auto sr = getSampleRate();
    if (sr <= 0.0)
        return;

    const auto maxFrequency = static_cast<float>(sr * 0.45);
    const auto safeFrequency = [maxFrequency](float frequency)
    {
        return juce::jlimit(10.0f, maxFrequency, frequency);
    };

    auto addResponse = [&](const Coefficients::Ptr& coefficients, bool enabled)
    {
        if (!enabled || coefficients == nullptr)
            return;

        for (size_t i = 0; i < numPoints; ++i)
        {
            const auto magnitude = coefficients->getMagnitudeForFrequency(
                juce::jlimit(1.0, sr * 0.499, frequenciesHz[i]), sr);
            responseDb[i] += juce::Decibels::gainToDecibels(
                static_cast<float>(magnitude), -120.0f);
        }
    };

    addResponse(Coefficients::makeHighPass(sr, safeFrequency(value("HPFFREQ")), 0.707f),
                value("HPFON") >= 0.5f);
    addResponse(Coefficients::makeLowShelf(sr, safeFrequency(value("LOWFREQ")), value("LOWQ"),
                    juce::Decibels::decibelsToGain(value("LOWGAIN"))),
                value("LOWON") >= 0.5f);
    addResponse(Coefficients::makePeakFilter(sr, safeFrequency(value("LOWMIDFREQ")), value("LOWMIDQ"),
                    juce::Decibels::decibelsToGain(value("LOWMIDGAIN"))),
                value("LOWMIDON") >= 0.5f);
    addResponse(Coefficients::makePeakFilter(sr, safeFrequency(value("MIDFREQ")), value("MIDQ"),
                    juce::Decibels::decibelsToGain(value("MIDGAIN"))),
                value("MIDON") >= 0.5f);
    addResponse(Coefficients::makePeakFilter(sr, safeFrequency(value("HIGHMIDFREQ")), value("HIGHMIDQ"),
                    juce::Decibels::decibelsToGain(value("HIGHMIDGAIN"))),
                value("HIGHMIDON") >= 0.5f);
    addResponse(Coefficients::makeHighShelf(sr, safeFrequency(value("HIGHFREQ")), value("HIGHQ"),
                    juce::Decibels::decibelsToGain(value("HIGHGAIN"))),
                value("HIGHON") >= 0.5f);
    addResponse(Coefficients::makeLowPass(sr, safeFrequency(value("LPFFREQ")), 0.707f),
                value("LPFON") >= 0.5f);
}

float AnalogEQAudioProcessor::getSpectrumMagnitude(bool postEQ, int bin) const noexcept
{
    if (bin < 0 || bin >= fftBins)
        return 0.0f;

    return (postEQ ? outputSpectrum[(size_t)bin] : inputSpectrum[(size_t)bin])
        .load(std::memory_order_relaxed);
}

void AnalogEQAudioProcessor::pushAnalyzerSamples(const juce::AudioBuffer<float>& postEQMono, int numSamples)
{

    for (int sample = 0; sample < numSamples; ++sample)
    {
        inputFifo[(size_t)analyzerWritePosition] = analyzerInputBuffer.getSample(0, sample);
        outputFifo[(size_t)analyzerWritePosition] = postEQMono.getSample(0, sample);
        analyzerWritePosition = (analyzerWritePosition + 1) % fftSize;

        if (++analyzerSamplesSinceFFT >= fftHopSize)
        {
            analyzerSamplesSinceFFT = 0;

            for (int i = 0; i < fftSize; ++i)
            {
                const int index = (analyzerWritePosition + i) % fftSize;
                fftInputData[(size_t)i] = inputFifo[(size_t)index];
                fftOutputData[(size_t)i] = outputFifo[(size_t)index];
            }
            std::fill(fftInputData.begin() + fftSize, fftInputData.end(), 0.0f);
            std::fill(fftOutputData.begin() + fftSize, fftOutputData.end(), 0.0f);

            fftWindow.multiplyWithWindowingTable(fftInputData.data(), fftSize);
            fftWindow.multiplyWithWindowingTable(fftOutputData.data(), fftSize);
            fft.performFrequencyOnlyForwardTransform(fftInputData.data());
            fft.performFrequencyOnlyForwardTransform(fftOutputData.data());

            for (int bin = 0; bin < fftBins; ++bin)
            {
                const auto inputMagnitude = fftInputData[(size_t)bin] * (4.0f / static_cast<float>(fftSize));
                const auto outputMagnitude = fftOutputData[(size_t)bin] * (4.0f / static_cast<float>(fftSize));

                const auto oldInput = inputSpectrum[(size_t)bin].load(std::memory_order_relaxed);
                const auto oldOutput = outputSpectrum[(size_t)bin].load(std::memory_order_relaxed);
                inputSpectrum[(size_t)bin].store(juce::jmax(inputMagnitude, oldInput * 0.78f),
                                                  std::memory_order_relaxed);
                outputSpectrum[(size_t)bin].store(juce::jmax(outputMagnitude, oldOutput * 0.78f),
                                                   std::memory_order_relaxed);
            }
        }
    }
}

void AnalogEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const int inputChannels = juce::jmax(1, getTotalNumInputChannels());
    const bool canAnalyze = numSamples <= analyzerInputBuffer.getNumSamples();

    if (canAnalyze)
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float mono = 0.0f;
            for (int channel = 0; channel < getTotalNumInputChannels(); ++channel)
                mono += buffer.getSample(channel, sample);
            analyzerInputBuffer.setSample(0, sample, mono / static_cast<float>(inputChannels));
        }
    }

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

    // Capture the corrected signal before the analog/output stage so the FFT comparison
    // isolates the EQ curve itself: INPUT versus POST-EQ.
    if (canAnalyze)
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float mono = 0.0f;
            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                mono += buffer.getSample(channel, sample);
            analyzerPostEQBuffer.setSample(0, sample, mono / static_cast<float>(juce::jmax(1, buffer.getNumChannels())));
        }
    }

    const float outputGain = juce::Decibels::decibelsToGain(value("OUTPUT"));
    const float drive = value("DRIVE") * 0.01f;
    const float saturation = value("SATURATION") * 0.01f;
    const bool analog = value("ANALOG") >= 0.5f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < numSamples; ++sample)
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

    if (canAnalyze)
        pushAnalyzerSamples(analyzerPostEQBuffer, numSamples);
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
