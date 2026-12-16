#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::StringArray bandIDs { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
constexpr int fftHopSize = AnalogEQAudioProcessor::fftSize / 2;

struct FactoryPreset
{
    const char* name;
    const char* description;
    float drive, saturation, output;
    std::array<float, 7> frequency;
    std::array<float, 7> gain;
    std::array<float, 7> q;
};

// Profiles are starting points for different sources and arrangements.
// Values are intentionally moderate; the correct setting depends on the recording,
// tuning, pickups, microphone, arrangement and gain staging.
const std::array<FactoryPreset, 28> factoryPresets {{
    { "Init / Flat", "Neutral starting point with no added EQ or saturation.", 0.0f, 0.0f, 0.0f,
      {{35, 100, 350, 1800, 5000, 12000, 19000}},
      {{0, 0, 0, 0, 0, 0, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "Warm Vocal", "Gentle warmth, presence and a restrained top-end lift.", 12.0f, 24.0f, -0.5f,
      {{75, 120, 280, 3000, 6500, 14000, 19000}},
      {{0, 1.2f, -1.5f, 2.2f, -0.8f, 1.8f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.85f, 1.1f, 0.707f, 0.707f}} },
    { "Air & Clarity", "Subtle low-mid cleanup with added upper-air detail.", 4.0f, 8.0f, -0.2f,
      {{65, 110, 350, 2400, 5200, 12500, 19500}},
      {{0, -0.5f, -1.0f, 1.0f, 0.8f, 2.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 1.0f, 0.707f, 0.707f}} },
    { "Punchy Mix", "Broad low-end weight and upper-mid punch for a dense mix.", 22.0f, 38.0f, -1.0f,
      {{32, 90, 250, 1200, 4500, 11500, 19500}},
      {{0, 2.5f, -2.0f, 1.5f, 1.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.9f, 1.0f, 0.707f, 0.707f}} },
    { "Gentle Master", "Small tonal contour and light harmonic density for a mix bus.", 5.0f, 10.0f, -0.3f,
      {{30, 75, 300, 2000, 6000, 12000, 19500}},
      {{0, 0.7f, -0.7f, 0.5f, -0.5f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 1.0f, 0.707f, 0.707f}} },

    // METAL — electric guitars and bass
    { "METAL | Modern Rhythm", "Tight low end, reduced mud and defined pick attack.", 10.0f, 22.0f, -0.6f,
      {{85, 110, 300, 950, 3500, 10500, 15000}},
      {{0, -1.0f, -3.0f, -1.0f, 3.0f, 1.5f, 0}},
      {{0.707f, 0.8f, 1.15f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Drop-Tuned Tight", "Controls extended low-string energy and adds note definition.", 16.0f, 30.0f, -1.0f,
      {{75, 95, 250, 900, 4200, 11000, 13800}},
      {{0, -2.0f, -2.8f, -0.8f, 3.4f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.85f, 0.707f, 0.707f}} },
    { "METAL | Thrash Rhythm", "Fast, forward rhythm tone with trimmed low mids and bite.", 13.0f, 27.0f, -0.8f,
      {{90, 125, 350, 1300, 3300, 8200, 15000}},
      {{0, -1.2f, -2.2f, -0.4f, 2.8f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Death Grind", "Aggressive pick and grind presence with controlled boom.", 20.0f, 38.0f, -1.2f,
      {{80, 105, 430, 1500, 4500, 9500, 14500}},
      {{0, -0.8f, -3.0f, 0.6f, 3.2f, 0.6f, 0}},
      {{0.707f, 0.8f, 1.2f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Black Metal Bite", "Leaner lows and upper-mid edge while retaining some atmosphere.", 17.0f, 34.0f, -1.0f,
      {{115, 175, 500, 1600, 5400, 12000, 17200}},
      {{0, -2.0f, -2.2f, 0.8f, 2.2f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.15f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "METAL | Doom / Stoner", "Thick low mids, softer top and heavier harmonic texture.", 24.0f, 46.0f, -1.3f,
      {{55, 110, 300, 900, 2500, 7200, 10800}},
      {{0, 2.2f, 1.0f, -1.8f, -1.0f, -2.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 1.0f, 0.8f, 0.707f}} },
    { "METAL | Djent Attack", "Tight transient focus, reduced boxiness and a crisp upper-mid edge.", 18.0f, 34.0f, -1.0f,
      {{90, 100, 280, 1100, 4100, 10200, 16000}},
      {{0, -2.0f, -3.0f, 0.5f, 3.8f, 1.2f, 0}},
      {{0.707f, 0.8f, 1.15f, 1.0f, 0.85f, 0.707f, 0.707f}} },
    { "METAL | Lead Guitar", "Forward lead tone with focused mids and smoother low end.", 12.0f, 22.0f, -0.6f,
      {{110, 180, 480, 1600, 3300, 8500, 14200}},
      {{0, -2.0f, -1.2f, 2.0f, 2.4f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Vintage Heavy", "Fuller vintage voicing with a less sharp upper edge.", 22.0f, 34.0f, -1.0f,
      {{75, 120, 350, 950, 3000, 6800, 11200}},
      {{0, 1.0f, -1.0f, 1.4f, 1.2f, 0.4f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.8f, 0.707f}} },
    { "METAL | Bass Grind", "Low-end foundation with upper-mid articulation for busy bass lines.", 14.0f, 28.0f, -0.8f,
      {{35, 75, 220, 700, 1800, 5000, 9800}},
      {{0, 1.5f, -2.0f, 1.2f, 2.4f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },

    // ROCK — guitars, bass and vocal character
    { "ROCK | Classic Rhythm", "Balanced classic-rock body with a little midrange push.", 16.0f, 26.0f, -0.6f,
      {{75, 120, 300, 1200, 3000, 9000, 13200}},
      {{0, 1.0f, -1.0f, 1.0f, 1.6f, 0.6f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "ROCK | Hard Crunch", "Punchy hard-rock crunch with a cleaner low-mid pocket.", 20.0f, 32.0f, -0.9f,
      {{85, 110, 350, 1300, 3600, 8500, 14200}},
      {{0, 0.5f, -2.0f, 1.0f, 2.5f, 0.9f, 0}},
      {{0.707f, 0.85f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "ROCK | Alternative", "Modern alternative-rock balance with weight and clear presence.", 12.0f, 18.0f, -0.5f,
      {{70, 100, 280, 1000, 3200, 10000, 16200}},
      {{0, 1.0f, -1.5f, 0.5f, 1.5f, 1.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "ROCK | Punk Drive", "Lean, energetic voicing with a tight low end and cutting mids.", 22.0f, 34.0f, -1.0f,
      {{95, 130, 400, 1500, 4000, 9500, 14200}},
      {{0, -1.0f, -1.8f, 1.0f, 2.0f, 0.5f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "ROCK | Grunge Wall", "Dense midrange wall with softened upper treble.", 20.0f, 40.0f, -1.2f,
      {{70, 100, 350, 1400, 2800, 7000, 11800}},
      {{0, 1.5f, -1.0f, 1.0f, 1.8f, -0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.9f, 0.8f, 0.707f}} },
    { "ROCK | Blues Lead", "Warm lead tone with vocal-like mids and a rounded top.", 15.0f, 23.0f, -0.5f,
      {{100, 180, 400, 1200, 2800, 6500, 12600}},
      {{0, -1.5f, -1.0f, 2.0f, 2.0f, 0.8f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.9f, 0.95f, 0.8f, 0.707f}} },
    { "ROCK | Indie Clean", "Cleaner guitar voicing with less low-mid congestion and extra air.", 5.0f, 9.0f, -0.2f,
      {{100, 200, 450, 1800, 4000, 10000, 17200}},
      {{0, -2.0f, -1.0f, 1.0f, 1.5f, 1.4f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.95f, 0.707f, 0.707f}} },
    { "ROCK | Classic Bass", "Rounded bass foundation with enough upper-mid note definition.", 8.0f, 15.0f, -0.3f,
      {{35, 80, 250, 800, 2200, 6000, 10200}},
      {{0, 2.0f, -1.5f, 0.6f, 1.1f, 0.4f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },

    // MIX AND SOURCE SUPPORT
    { "MIX | Metal Bus Tight", "Subtle mix-bus contour for a dense metal arrangement.", 4.0f, 9.0f, -0.8f,
      {{28, 70, 250, 1000, 4000, 12000, 18500}},
      {{0, 0.5f, -1.0f, 0.0f, 1.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MIX | Rock Bus Glue", "Gentle low-mid cleanup and top-end openness for a rock bus.", 6.0f, 12.0f, -0.6f,
      {{25, 80, 300, 1500, 3500, 12000, 18800}},
      {{0, 0.8f, -0.8f, 0.5f, 0.8f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "DRUMS | Metal Kick", "Kick weight and beater attack with a restrained low-mid cut.", 10.0f, 18.0f, -0.5f,
      {{30, 65, 250, 3500, 5200, 10500, 16500}},
      {{0, 2.0f, -2.0f, 1.5f, 2.0f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Snare Crack", "Snare body and crack with reduced boxiness.", 8.0f, 15.0f, -0.4f,
      {{90, 180, 450, 1500, 4500, 10000, 17600}},
      {{0, 1.0f, -2.0f, 0.5f, 2.5f, 1.2f, 0}},
      {{0.707f, 0.9f, 1.1f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "VOCAL | Rock Presence", "Rock vocal focus: controlled lows, presence and a touch of air.", 4.0f, 7.0f, -0.3f,
      {{100, 180, 320, 2000, 4200, 12000, 18500}},
      {{0, -1.0f, -1.5f, 1.0f, 2.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} }
}};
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

void AnalogEQAudioProcessor::setParameterValue(const juce::String& id, float newValue)
{
    if (auto* parameter = parameters.getParameter(id))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(newValue));
}

juce::StringArray AnalogEQAudioProcessor::getFactoryPresetNames()
{
    juce::StringArray names;
    for (const auto& preset : factoryPresets)
        names.add(preset.name);
    return names;
}

juce::String AnalogEQAudioProcessor::getFactoryPresetDescription(int presetIndex)
{
    if (!juce::isPositiveAndBelow(presetIndex, (int)factoryPresets.size()))
        return {};
    return factoryPresets[(size_t)presetIndex].description;
}

void AnalogEQAudioProcessor::loadFactoryPreset(int presetIndex)
{
    if (!juce::isPositiveAndBelow(presetIndex, (int)factoryPresets.size()))
        return;

    const auto& preset = factoryPresets[(size_t)presetIndex];
    setParameterValue("ANALOG", 1.0f);
    setParameterValue("DRIVE", preset.drive);
    setParameterValue("SATURATION", preset.saturation);
    setParameterValue("OUTPUT", preset.output);

    for (int i = 0; i < bandIDs.size(); ++i)
    {
        const auto id = bandIDs[i];
        setParameterValue(id + "ON", 1.0f);
        setParameterValue(id + "FREQ", preset.frequency[(size_t)i]);
        setParameterValue(id + "GAIN", preset.gain[(size_t)i]);
        setParameterValue(id + "Q", preset.q[(size_t)i]);
    }
}

juce::File AnalogEQAudioProcessor::getUserPresetDirectory() const
{
    auto directory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("MikeTheGrind Audio")
        .getChildFile("Analog EQ")
        .getChildFile("Presets");
    directory.createDirectory();
    return directory;
}

bool AnalogEQAudioProcessor::saveUserPreset(const juce::File& destination)
{
    auto target = destination.withFileExtension("xml");
    if (!target.getParentDirectory().exists())
        target.getParentDirectory().createDirectory();

    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml == nullptr)
        return false;

    xml->setAttribute("plugin", "MIKETHEGRIND AUDIO - ANALOG EQ");
    return xml->writeTo(target);
}

bool AnalogEQAudioProcessor::loadUserPreset(const juce::File& source)
{
    auto xml = juce::XmlDocument::parse(source);
    if (xml == nullptr || !xml->hasTagName(parameters.state.getType()))
        return false;

    auto restoredState = juce::ValueTree::fromXml(*xml);
    if (!restoredState.isValid())
        return false;

    parameters.replaceState(restoredState);
    return true;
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

    saturatorOversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(getTotalNumOutputChannels()), 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    saturatorOversampling->initProcessing(static_cast<size_t>(samplesPerBlock));
    saturatorOversampling->reset();
    setLatencySamples(juce::roundToInt(saturatorOversampling->getLatencyInSamples()));

    const auto oversampledRate = sampleRate * (double)saturatorOversampling->getOversamplingFactor();
    driveSmoother.reset(oversampledRate, 0.025);
    saturationSmoother.reset(oversampledRate, 0.025);
    outputGainSmoother.reset(oversampledRate, 0.020);
    analogBlendSmoother.reset(oversampledRate, 0.020);
    driveSmoother.setCurrentAndTargetValue(value("DRIVE"));
    saturationSmoother.setCurrentAndTargetValue(value("SATURATION"));
    outputGainSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(value("OUTPUT")));
    analogBlendSmoother.setCurrentAndTargetValue(value("ANALOG") >= 0.5f ? 1.0f : 0.0f);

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

    // The analog stage is processed at 2x sample rate to reduce nonlinear aliasing.
    driveSmoother.setTargetValue(value("DRIVE"));
    saturationSmoother.setTargetValue(value("SATURATION"));
    outputGainSmoother.setTargetValue(juce::Decibels::decibelsToGain(value("OUTPUT")));
    analogBlendSmoother.setTargetValue(value("ANALOG") >= 0.5f ? 1.0f : 0.0f);

    juce::dsp::AudioBlock<const float> inputBlock(buffer);
    auto oversampledBlock = saturatorOversampling->processSamplesUp(inputBlock);

    for (size_t sample = 0; sample < oversampledBlock.getNumSamples(); ++sample)
    {
        // Advance each smoother once per audio frame so left and right channels
        // always receive identical gain and saturation values.
        const float drivePercent = driveSmoother.getNextValue();
        const float saturation = juce::jlimit(0.0f, 1.0f, saturationSmoother.getNextValue() * 0.01f);
        const float analogBlend = analogBlendSmoother.getNextValue();
        const float outputGain = outputGainSmoother.getNextValue();

        const float driveDb = drivePercent * 0.18f; // 0..18 dB of preamp drive.
        const float driveGain = juce::Decibels::decibelsToGain(driveDb);
        const float makeup = juce::Decibels::decibelsToGain(-driveDb * 0.35f);
        const float curve = 1.0f + saturation * 5.0f;
        const float bias = saturation * 0.10f;
        const float biasTanh = std::tanh(bias * curve);
        const float slope = juce::jmax(0.001f, curve * (1.0f - biasTanh * biasTanh));
        const float asymmetryMix = saturation * 0.25f;

        for (size_t channel = 0; channel < oversampledBlock.getNumChannels(); ++channel)
        {
            auto* samples = oversampledBlock.getChannelPointer(channel);
            const float dry = samples[sample];
            float wet = dry * driveGain;

            if (saturation > 0.0001f)
            {
                // A normalized soft-knee curve keeps low-level gain stable while increasing
                // harmonic density as Saturation rises. A small bias adds controllable even harmonics.
                const float symmetric = std::tanh(wet * curve) / curve;
                const float asymmetric = (std::tanh((wet + bias) * curve) - biasTanh) / slope;
                const float shaped = symmetric * (1.0f - asymmetryMix) + asymmetric * asymmetryMix;
                wet += (shaped - wet) * saturation;
            }

            // Partial automatic makeup compensates some of the preamp gain without removing
            // the natural increase in density and loudness.
            wet *= makeup;
            const float analogOutput = dry + (wet - dry) * analogBlend;
            samples[sample] = analogOutput * outputGain;
        }
    }

    juce::dsp::AudioBlock<float> outputBlock(buffer);
    saturatorOversampling->processSamplesDown(outputBlock);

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
