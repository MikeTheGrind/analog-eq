#pragma once
#include <JuceHeader.h>

class AnalogEQAudioProcessor final : public juce::AudioProcessor, private juce::Thread
{
public:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int fftBins = fftSize / 2;

    AnalogEQAudioProcessor();
    ~AnalogEQAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Analog EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    static juce::StringArray getFactoryPresetCategories();
    static juce::StringArray getFactoryPresetNames();
    static juce::StringArray getFactoryPresetNames(int categoryIndex);
    static int getFactoryPresetIndexForCategoryOption(int categoryIndex, int optionIndex);
    static juce::String getFactoryPresetDescription(int presetIndex);
    static juce::StringArray getTuningOptions(int instrument, int stringCount);
    static int getTuningCount();
    static int getTuningIndexForOption(int instrument, int stringCount, int optionIndex);
    static int getTuningIndexByName(int instrument, int stringCount, const juce::String& name);
    static juce::String getTuningSummary(int tuningIndex);
    void loadFactoryPreset(int presetIndex);
    bool saveUserPreset(const juce::File& destination);
    bool loadUserPreset(const juce::File& source);
    juce::File getUserPresetDirectory() const;

    // Frequency response is calculated from the same JUCE filter designs used by the DSP chain.
    void calculateEQResponse(const double* frequenciesHz, double* responseDb, size_t numPoints) const;
    float calculateBandGainForResponse(int band, double frequencyHz, float targetCombinedDb) const;
    float getSpectrumMagnitude(bool postEQ, int bin) const noexcept;
    double getAnalysisSampleRate() const noexcept { return getSampleRate(); }
    float getInputMeterDb() const noexcept { return inputMeterDb.load(std::memory_order_relaxed); }
    float getOutputMeterDb() const noexcept { return outputMeterDb.load(std::memory_order_relaxed); }
    void setAnalysisEnabled(bool enabled) noexcept
    {
        analysisEnabled.store(enabled, std::memory_order_relaxed);
        if (enabled)
        {
            if (!isThreadRunning())
                startThread();
        }
        else if (isThreadRunning())
        {
            stopThread(1000);
        }
    }

private:
    void run() override;

    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefficients = juce::dsp::IIR::Coefficients<float>;
    using StereoFilter = juce::dsp::ProcessorDuplicator<Filter, Coefficients>;

    struct FilterParameterRefs
    {
        std::atomic<float>* frequency = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        std::atomic<float>* enabled = nullptr;
        float lastFrequency = 0.0f;
        float lastGain = 0.0f;
        float lastQ = 0.0f;
    };

    std::array<StereoFilter, 7> filters;
    std::array<FilterParameterRefs, 7> filterParameters;
    std::array<std::array<std::atomic<float>, 6>, 7> responseCoefficients {};
    std::array<std::atomic<bool>, 7> responseBandEnabled {};
    bool filterParametersInitialised = false; // Audio-thread owned.
    std::atomic<bool> analysisEnabled { false };
    std::atomic<float> inputMeterDb { -60.0f };
    std::atomic<float> outputMeterDb { -60.0f };
    juce::dsp::ProcessSpec spec {};
    void updateFilters();
    float value(const juce::String& parameterID) const;
    void setParameterValue(const juce::String& parameterID, float newValue);

    // 2x oversampling reduces aliasing in the nonlinear analogue stage.
    std::unique_ptr<juce::dsp::Oversampling<float>> saturatorOversampling;
    juce::SmoothedValue<float> driveSmoother;
    juce::SmoothedValue<float> saturationSmoother;
    juce::SmoothedValue<float> outputGainSmoother;
    juce::SmoothedValue<float> analogBlendSmoother;
    void enqueueAnalyzerSamples(int numSamples);
    void processAnalyzerSamples(const float* input, const float* postEQ, int numSamples);

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> fftWindow {
        fftSize, juce::dsp::WindowingFunction<float>::hann, false
    };
    juce::AudioBuffer<float> analyzerInputBuffer;
    juce::AudioBuffer<float> analyzerPostEQBuffer;
    static constexpr int analyzerQueueSize = 16384;
    juce::AbstractFifo analyzerQueue { analyzerQueueSize };
    std::array<float, analyzerQueueSize> queuedInputSamples {};
    std::array<float, analyzerQueueSize> queuedOutputSamples {};
    std::array<float, fftSize> inputFifo {};
    std::array<float, fftSize> outputFifo {};
    std::array<float, fftSize * 2> fftInputData {};
    std::array<float, fftSize * 2> fftOutputData {};
    std::array<std::atomic<float>, fftBins> inputSpectrum {};
    std::array<std::atomic<float>, fftBins> outputSpectrum {};
    int analyzerWritePosition = 0;
    int analyzerSamplesSinceFFT = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogEQAudioProcessor)
};
