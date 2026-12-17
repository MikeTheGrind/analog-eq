#pragma once
#include "PluginProcessor.h"

class EmberForgeLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                              bool isMouseOverButton, bool isButtonDown) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool isMouseOverButton, bool isButtonDown) override;
};

class AnalogEQAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit AnalogEQAudioProcessorEditor(AnalogEQAudioProcessor&);
    ~AnalogEQAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    static constexpr int curvePoints = 256;
    static constexpr int spectrumPoints = 220;

    struct BandControls
    {
        juce::Slider frequency, gain, q;
        juce::ToggleButton enabled;
        juce::Label title, frequencyCaption, gainCaption, qCaption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enabledAttachment;
    };

    EmberForgeLookAndFeel emberLookAndFeel; // Must outlive all child controls.
    AnalogEQAudioProcessor& processor;
    juce::Label brand, productName, footer, graphLegend;
    juce::ToggleButton suggestEQToggle;
    juce::TextButton suggestEQApplyButton { "APPLY SUGGESTION" };
    juce::ComboBox presetCategorySelector, presetSelector;
    juce::ComboBox instrumentSelector, stringCountSelector, tuningSelector;
    juce::Label tuningSetupLabel, tuningInfo;
    juce::ToggleButton analogToggle;
    juce::Slider driveSlider, saturationSlider, outputSlider;
    juce::Label driveLabel, saturationLabel, outputLabel, presetLabel, presetStatus;
    juce::TextButton previousPresetButton { "<" };
    juce::TextButton nextPresetButton { ">" };
    juce::TextButton savePresetButton { "SAVE" };
    juce::TextButton loadPresetButton { "LOAD" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> analogAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> saturationAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::array<std::unique_ptr<BandControls>, 7> bands;

    juce::Rectangle<float> graphBounds;
    std::array<double, curvePoints> responseFrequenciesHz {};
    std::array<double, curvePoints> responseDbCache {};
    std::array<float, curvePoints> suggestedEqDb {};
    std::array<float, 28> cachedEqParameterValues {};
    double cachedEqSampleRate = 0.0;
    bool eqResponseCacheValid = false;
    bool suggestionAvailable = false;
    int suggestionUpdateCounter = 0;
    int selectedBand = -1;
    int lastInstrument = -1;
    int lastStringChoice = -1;
    int lastTuningChoice = -1;
    juce::RangedAudioParameter* draggedFrequency = nullptr;
    juce::RangedAudioParameter* draggedGain = nullptr;

    void styleKnob(juce::Slider&);
    void refreshTuningSelector();
    void refreshFactoryPresetSelector();
    void updateEQResponseCacheIfNeeded();
    float getCachedResponseAtFrequency(float frequency) const;
    void updateSuggestedEQ();
    float getSuggestedCorrectionAtFrequency(float frequency) const;
    void applySuggestedEQ();
    void timerCallback() override;
    float parameterValue(const juce::String& id) const;
    juce::Point<float> graphPointForBand(int band) const;
    float frequencyFromGraphX(float x) const;
    float gainFromGraphY(float y) const;
    static float graphYForDb(float db, const juce::Rectangle<float>& bounds);
    void drawSpectrum(juce::Graphics&, bool postEQ, juce::Colour colour);
    void setParameterFromGesture(juce::RangedAudioParameter*, float value);
    void setParameterFromControl(juce::RangedAudioParameter*, float value);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogEQAudioProcessorEditor)
};
