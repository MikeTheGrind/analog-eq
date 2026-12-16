#pragma once
#include "PluginProcessor.h"

class AnalogEQAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AnalogEQAudioProcessorEditor(AnalogEQAudioProcessor&);
    ~AnalogEQAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct BandControls
    {
        juce::Slider frequency, gain, q;
        juce::Label title;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qAttachment;
    };

    AnalogEQAudioProcessor& processor;
    juce::Label brand, productName, footer;
    juce::ComboBox presetSelector;
    juce::ToggleButton analogToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> analogAttachment;
    std::array<std::unique_ptr<BandControls>, 7> bands;

    void styleKnob(juce::Slider&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogEQAudioProcessorEditor)
};
