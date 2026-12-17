#include "PluginEditor.h"

namespace
{
const juce::Colour background(0xff07090a);
const juce::Colour panel(0xff171514);
const juce::Colour gold(0xffffa33b);
const juce::Colour text(0xfff0e7dc);
const juce::Colour muted(0xffa08e7d);
const juce::Colour inputSpectrumColour(0xff79a7ad);
const juce::StringArray ids { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
const juce::StringArray names { "HIGH PASS", "LOW", "LOW MID", "MID", "HIGH MID", "HIGH", "LOW PASS" };
constexpr double minFrequency = 20.0;
constexpr double maxFrequency = 20000.0;
}


void EmberForgeLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPosProportional, float rotaryStartAngle,
                                              float rotaryEndAngle, juce::Slider&)
{
    auto area = juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height).reduced(7.0f);
    const float diameter = juce::jmin(area.getWidth(), area.getHeight());
    const float radius = diameter * 0.39f;
    const auto centre = area.getCentre();
    const float cx = centre.x;
    const float cy = centre.y - 2.0f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colour(0xff050607));
    g.fillEllipse(cx - radius - 5.0f, cy - radius - 5.0f, (radius + 5.0f) * 2.0f, (radius + 5.0f) * 2.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff51463b), cx, cy - radius,
                                           juce::Colour(0xff151311), cx, cy + radius, false));
    g.fillEllipse(cx - radius - 2.5f, cy - radius - 2.5f, (radius + 2.5f) * 2.0f, (radius + 2.5f) * 2.0f);
    g.setColour(juce::Colour(0xffa77b51));
    g.drawEllipse(cx - radius - 2.5f, cy - radius - 2.5f, (radius + 2.5f) * 2.0f, (radius + 2.5f) * 2.0f, 1.0f);

    juce::Path track;
    track.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff080a0b));
    g.strokePath(track, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(juce::Colour(0xffffa33b));
    g.strokePath(valueArc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff51483f), cx - radius * 0.55f,
                                           cy - radius * 0.75f, juce::Colour(0xff171514),
                                           cx + radius * 0.5f, cy + radius * 0.75f, false));
    g.fillEllipse(cx - radius * 0.77f, cy - radius * 0.77f, radius * 1.54f, radius * 1.54f);
    g.setColour(juce::Colour(0xff9b8064).withAlpha(0.7f));
    g.drawEllipse(cx - radius * 0.77f, cy - radius * 0.77f, radius * 1.54f, radius * 1.54f, 1.0f);

    juce::Path pointer;
    pointer.startNewSubPath(cx, cy);
    pointer.lineTo(cx + std::cos(angle - juce::MathConstants<float>::halfPi) * radius * 0.57f,
                   cy + std::sin(angle - juce::MathConstants<float>::halfPi) * radius * 0.57f);
    g.setColour(juce::Colour(0xffffd09a));
    g.strokePath(pointer, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xffffa33b));
    g.fillEllipse(cx - 2.8f, cy - 2.8f, 5.6f, 5.6f);
}

void EmberForgeLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                          int, int, int, int, juce::ComboBox&)
{
    auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float)width - 1.0f, (float)height - 1.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30271f), bounds.getX(), bounds.getY(),
                                           juce::Colour(0xff0a0d0e), bounds.getRight(), bounds.getBottom(), false));
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(juce::Colour(0xff95623a));
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    const float cx = (float)width - 17.0f;
    const float cy = (float)height * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(cx - 4.0f, cy - 2.0f);
    arrow.lineTo(cx, cy + 2.5f);
    arrow.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(isButtonDown ? juce::Colour(0xffffd09a) : juce::Colour(0xffffa33b));
    g.strokePath(arrow, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}

void EmberForgeLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                  const juce::Colour&, bool isMouseOverButton,
                                                  bool isButtonDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const auto top = isButtonDown ? juce::Colour(0xff633b20) : juce::Colour(0xff30251c);
    const auto bottom = isButtonDown ? juce::Colour(0xff21130c) : juce::Colour(0xff0d1011);
    g.setGradientFill(juce::ColourGradient(top, bounds.getX(), bounds.getY(),
                                           bottom, bounds.getRight(), bounds.getBottom(), false));
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(isMouseOverButton ? juce::Colour(0xffffbd72) : juce::Colour(0xff95623a));
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

void EmberForgeLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                              bool isMouseOverButton, bool isButtonDown)
{
    auto bounds = button.getLocalBounds().toFloat();
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.setColour(juce::Colour(0xffe6d5c1));
    g.drawFittedText(button.getButtonText(), bounds.withRight(bounds.getRight() - 48.0f).toNearestInt(),
                     juce::Justification::centredLeft, 1);

    auto switchBounds = juce::Rectangle<float>(bounds.getRight() - 39.0f,
                                                bounds.getCentreY() - 9.0f, 34.0f, 18.0f);
    const bool active = button.getToggleState();
    g.setColour(juce::Colour(0xff050708));
    g.fillRoundedRectangle(switchBounds, 9.0f);
    g.setColour(active ? juce::Colour(0xffffa33b) : juce::Colour(0xff76685b));
    g.drawRoundedRectangle(switchBounds, 9.0f, 1.0f);

    const float knobX = active ? switchBounds.getRight() - 9.0f : switchBounds.getX() + 9.0f;
    g.setGradientFill(juce::ColourGradient(
        active ? juce::Colour(0xffffd09a) : juce::Colour(0xffb7a89a),
        knobX, switchBounds.getY(),
        active ? juce::Colour(0xffcf6c20) : juce::Colour(0xff514940),
        knobX, switchBounds.getBottom(), false));
    g.fillEllipse(knobX - 6.0f, switchBounds.getCentreY() - 6.0f, 12.0f, 12.0f);
    if (isMouseOverButton || isButtonDown)
    {
        g.setColour(juce::Colour(0xffffc27a).withAlpha(0.22f));
        g.drawRoundedRectangle(switchBounds.expanded(2.0f), 11.0f, 1.0f);
    }
}

AnalogEQAudioProcessorEditor::AnalogEQAudioProcessorEditor(AnalogEQAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    // Do not trigger resized() until all dynamically allocated band controls exist.
    setWantsKeyboardFocus(false);
    setResizable(true, true);
    setResizeLimits(980, 728, 1800, 1336);
    processor.setAnalysisEnabled(true);

    brand.setText("MIKETHEGRIND AUDIO  /  ANALOG SERIES", juce::dontSendNotification);
    brand.setColour(juce::Label::textColourId, juce::Colour(0xffffb35c));
    brand.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
    addAndMakeVisible(brand);

    productName.setText("ANALOG EQ", juce::dontSendNotification);
    productName.setColour(juce::Label::textColourId, text);
    productName.setFont(juce::Font(juce::FontOptions(34.0f).withStyle("Bold")));
    addAndMakeVisible(productName);

    graphLegend.setText("LIVE SPECTRUM", juce::dontSendNotification);
    graphLegend.setColour(juce::Label::textColourId, muted);
    graphLegend.setFont(juce::Font(11.0f, juce::Font::bold));
    addAndMakeVisible(graphLegend);

    // Instrument, string-count and tuning selectors are serialized APVTS choices.
    tuningSetupLabel.setText("TUNING & INSTRUMENT SETUP", juce::dontSendNotification);
    tuningSetupLabel.setColour(juce::Label::textColourId, gold);
    tuningSetupLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    addAndMakeVisible(tuningSetupLabel);

    instrumentSelector.addItem("Electric Guitar", 1);
    instrumentSelector.addItem("Bass Guitar", 2);
    instrumentSelector.setTooltip("Choose the instrument family.");
    stringCountSelector.addItem("4 strings", 1);
    stringCountSelector.addItem("5 strings", 2);
    stringCountSelector.addItem("6 strings", 3);
    stringCountSelector.addItem("7 strings", 4);
    stringCountSelector.addItem("8 strings", 5);
    stringCountSelector.addItem("9 strings", 6);
    stringCountSelector.setTooltip("Choose the number of strings.");
    tuningSelector.setTooltip("Available tunings depend on the selected instrument and string count.");

    for (auto* combo : { &instrumentSelector, &stringCountSelector, &tuningSelector })
    {
        combo->setLookAndFeel(&emberLookAndFeel);
        combo->setColour(juce::ComboBox::backgroundColourId, panel);
        combo->setColour(juce::ComboBox::textColourId, text);
        combo->setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff465052));
        addAndMakeVisible(*combo);
    }

    instrumentSelector.onChange = [this]
    {
        if (instrumentSelector.getSelectedId() > 0)
            setParameterFromControl(processor.parameters.getParameter("INSTRUMENT"),
                                    static_cast<float>(instrumentSelector.getSelectedId() - 1));
    };

    stringCountSelector.onChange = [this]
    {
        if (stringCountSelector.getSelectedId() > 0)
            setParameterFromControl(processor.parameters.getParameter("STRINGCOUNT"),
                                    static_cast<float>(stringCountSelector.getSelectedId() - 1));
    };

    tuningSelector.onChange = [this]
    {
        if (tuningSelector.getSelectedId() > 0)
            setParameterFromControl(processor.parameters.getParameter("TUNING"),
                                    static_cast<float>(tuningSelector.getSelectedId() - 1));
    };

    tuningInfo.setColour(juce::Label::textColourId, muted);
    tuningInfo.setFont(juce::Font(juce::FontOptions(10.0f)));
    addAndMakeVisible(tuningInfo);
    refreshTuningSelector();

    footer.setText("ANALOG CHARACTER  /  DIGITAL PRECISION", juce::dontSendNotification);
    footer.setColour(juce::Label::textColourId, gold);
    footer.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(footer);

    for (int i = 0; i < 7; ++i)
    {
        bands[(size_t)i] = std::make_unique<BandControls>();
        auto& b = *bands[(size_t)i];

        b.title.setText(names[i], juce::dontSendNotification);
        b.title.setColour(juce::Label::textColourId, text);
        b.title.setJustificationType(juce::Justification::centred);
        b.title.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        addAndMakeVisible(b.title);

        b.frequencyCaption.setText("FREQUENCY", juce::dontSendNotification);
        b.gainCaption.setText("GAIN", juce::dontSendNotification);
        b.qCaption.setText("Q / WIDTH", juce::dontSendNotification);
        for (auto* caption : { &b.frequencyCaption, &b.gainCaption, &b.qCaption })
        {
            caption->setColour(juce::Label::textColourId, juce::Colour(0xffc49a73));
            caption->setJustificationType(juce::Justification::centred);
            caption->setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
            addAndMakeVisible(*caption);
        }

        styleKnob(b.frequency);
        styleKnob(b.gain);
        styleKnob(b.q);
        addAndMakeVisible(b.frequency);
        addAndMakeVisible(b.gain);
        addAndMakeVisible(b.q);

        b.frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[i] + "FREQ", b.frequency);
        b.gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[i] + "GAIN", b.gain);
        b.qAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[i] + "Q", b.q);
    }

    analogToggle.setLookAndFeel(&emberLookAndFeel);
    analogToggle.setButtonText("ANALOG CHARACTER");
    analogToggle.setColour(juce::ToggleButton::textColourId, text);
    analogToggle.setColour(juce::ToggleButton::tickColourId, gold);
    addAndMakeVisible(analogToggle);
    analogAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "ANALOG", analogToggle);

    // Dedicated analogue controls are connected to the same automatable parameters used by DSP.
    driveLabel.setText("DRIVE", juce::dontSendNotification);
    saturationLabel.setText("SATURATION", juce::dontSendNotification);
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    for (auto* label : { &driveLabel, &saturationLabel, &outputLabel })
    {
        label->setColour(juce::Label::textColourId, text);
        label->setJustificationType(juce::Justification::centred);
        label->setFont(juce::Font(11.0f, juce::Font::bold));
        addAndMakeVisible(*label);
    }

    styleKnob(driveSlider);
    styleKnob(saturationSlider);
    styleKnob(outputSlider);
    driveSlider.setNumDecimalPlacesToDisplay(1);
    saturationSlider.setNumDecimalPlacesToDisplay(1);
    outputSlider.setNumDecimalPlacesToDisplay(1);
    addAndMakeVisible(driveSlider);
    addAndMakeVisible(saturationSlider);
    addAndMakeVisible(outputSlider);

    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "DRIVE", driveSlider);
    saturationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "SATURATION", saturationSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "OUTPUT", outputSlider);

    presetLabel.setText("FACTORY & USER PRESETS", juce::dontSendNotification);
    presetLabel.setColour(juce::Label::textColourId, gold);
    presetLabel.setFont(juce::Font(12.0f, juce::Font::bold));
    addAndMakeVisible(presetLabel);

    const auto factoryNames = AnalogEQAudioProcessor::getFactoryPresetNames();
    for (int i = 0; i < factoryNames.size(); ++i)
        presetSelector.addItem(factoryNames[i], i + 1);

    presetSelector.setSelectedId(1, juce::dontSendNotification);
    presetSelector.setLookAndFeel(&emberLookAndFeel);
    presetSelector.setColour(juce::ComboBox::backgroundColourId, panel);
    presetSelector.setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(presetSelector);
    presetSelector.onChange = [this]
    {
        const auto selectedID = presetSelector.getSelectedId();
        if (selectedID > 0)
        {
            processor.loadFactoryPreset(selectedID - 1);
            presetStatus.setText("FACTORY: " + presetSelector.getText() + "  —  "
                + AnalogEQAudioProcessor::getFactoryPresetDescription(selectedID - 1),
                juce::dontSendNotification);
        }
    };

    for (auto* button : { &savePresetButton, &loadPresetButton })
    {
        button->setLookAndFeel(&emberLookAndFeel);
        button->setColour(juce::TextButton::buttonColourId, panel);
        button->setColour(juce::TextButton::textColourOffId, gold);
        button->setColour(juce::TextButton::textColourOnId, text);
        addAndMakeVisible(*button);
    }

    presetStatus.setText("Factory profiles ready  |  User presets use XML files", juce::dontSendNotification);
    presetStatus.setColour(juce::Label::textColourId, muted);
    presetStatus.setFont(juce::Font(11.0f));
    addAndMakeVisible(presetStatus);

    savePresetButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Save Analog EQ preset",
            processor.getUserPresetDirectory().getChildFile("My Preset.xml"), "*.xml");

        const auto flags = juce::FileBrowserComponent::saveMode
                         | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
        {
            const auto selectedFile = chooser.getResult();
            if (selectedFile != juce::File())
            {
                const auto destination = selectedFile.withFileExtension("xml");
                if (processor.saveUserPreset(destination))
                    presetStatus.setText("SAVED: " + destination.getFileNameWithoutExtension(), juce::dontSendNotification);
                else
                    presetStatus.setText("Could not save preset file.", juce::dontSendNotification);
            }
            fileChooser.reset();
        });
    };

    loadPresetButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Load Analog EQ preset", processor.getUserPresetDirectory(), "*.xml");

        const auto flags = juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
        {
            const auto source = chooser.getResult();
            if (source != juce::File())
            {
                if (processor.loadUserPreset(source))
                {
                    presetSelector.setSelectedId(0, juce::dontSendNotification);
                    presetStatus.setText("LOADED: " + source.getFileNameWithoutExtension(), juce::dontSendNotification);
                }
                else
                {
                    presetStatus.setText("Invalid Analog EQ preset file.", juce::dontSendNotification);
                }
            }
            fileChooser.reset();
        });
    };

    startTimerHz(20);

    // Compact default size; the editor remains freely resizable within safe limits.
    setSize(1180, 876);
}

AnalogEQAudioProcessorEditor::~AnalogEQAudioProcessorEditor()
{
    stopTimer();
    processor.setAnalysisEnabled(false);
}

void AnalogEQAudioProcessorEditor::styleKnob(juce::Slider& slider)
{
    slider.setLookAndFeel(&emberLookAndFeel);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    slider.setColour(juce::Slider::rotarySliderFillColourId, gold);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff394346));
    slider.setColour(juce::Slider::thumbColourId, text);
    slider.setColour(juce::Slider::textBoxTextColourId, text);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, panel);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

float AnalogEQAudioProcessorEditor::parameterValue(const juce::String& id) const
{
    if (auto* p = processor.parameters.getRawParameterValue(id))
        return p->load(std::memory_order_relaxed);
    return 0.0f;
}

float AnalogEQAudioProcessorEditor::graphYForDb(float db, const juce::Rectangle<float>& bounds)
{
    const auto clamped = juce::jlimit(-24.0f, 24.0f, db);
    return bounds.getBottom() - ((clamped + 24.0f) / 48.0f) * bounds.getHeight();
}

juce::Point<float> AnalogEQAudioProcessorEditor::graphPointForBand(int band) const
{
    const auto frequency = parameterValue(ids[band] + "FREQ");
    const auto gain = (band == 0 || band == 6) ? 0.0f : parameterValue(ids[band] + "GAIN");
    const auto proportion = std::log(frequency / (float)minFrequency)
                          / std::log((float)(maxFrequency / minFrequency));
    const auto x = graphBounds.getX() + proportion * graphBounds.getWidth();
    const auto y = graphYForDb(gain, graphBounds);
    return { x, y };
}

float AnalogEQAudioProcessorEditor::frequencyFromGraphX(float x) const
{
    const auto proportion = juce::jlimit(0.0f, 1.0f,
        (x - graphBounds.getX()) / graphBounds.getWidth());
    return static_cast<float>(minFrequency * std::pow(maxFrequency / minFrequency, proportion));
}

float AnalogEQAudioProcessorEditor::gainFromGraphY(float y) const
{
    const auto proportion = juce::jlimit(0.0f, 1.0f,
        (graphBounds.getBottom() - y) / graphBounds.getHeight());
    return juce::jlimit(-18.0f, 18.0f, -24.0f + proportion * 48.0f);
}

void AnalogEQAudioProcessorEditor::setParameterFromGesture(juce::RangedAudioParameter* parameter, float newValue)
{
    if (parameter != nullptr)
        parameter->setValueNotifyingHost(parameter->convertTo0to1(newValue));
}

void AnalogEQAudioProcessorEditor::setParameterFromControl(juce::RangedAudioParameter* parameter, float newValue)
{
    if (parameter == nullptr)
        return;

    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(parameter->convertTo0to1(newValue));
    parameter->endChangeGesture();
}

void AnalogEQAudioProcessorEditor::drawSpectrum(juce::Graphics& g, bool postEQ, juce::Colour colour)
{
    const auto sampleRate = processor.getAnalysisSampleRate();
    if (sampleRate <= 0.0)
        return;

    juce::Path spectrumPath;
    bool started = false;

    for (int point = 0; point < spectrumPoints; ++point)
    {
        const auto proportion = static_cast<double>(point) / (spectrumPoints - 1);
        const auto frequency = minFrequency * std::pow(maxFrequency / minFrequency, proportion);
        const auto fractionalBin = frequency * AnalogEQAudioProcessor::fftSize / sampleRate;
        const auto bin = juce::jlimit(0.0, (double)(AnalogEQAudioProcessor::fftBins - 1), fractionalBin);
        const auto lowerBin = (int)std::floor(bin);
        const auto upperBin = juce::jmin(lowerBin + 1, AnalogEQAudioProcessor::fftBins - 1);
        const auto blend = (float)(bin - lowerBin);

        const auto lower = processor.getSpectrumMagnitude(postEQ, lowerBin);
        const auto upper = processor.getSpectrumMagnitude(postEQ, upperBin);
        const auto magnitude = juce::jmax(1.0e-7f, lower + (upper - lower) * blend);
        const auto db = juce::jlimit(-90.0f, 0.0f, juce::Decibels::gainToDecibels(magnitude, -90.0f));
        const auto y = graphBounds.getBottom() - ((db + 90.0f) / 90.0f) * graphBounds.getHeight();
        const auto x = graphBounds.getX() + (float)proportion * graphBounds.getWidth();

        if (!started)
        {
            spectrumPath.startNewSubPath(x, y);
            started = true;
        }
        else
        {
            spectrumPath.lineTo(x, y);
        }
    }

    g.setColour(colour);
    g.strokePath(spectrumPath, juce::PathStrokeType(postEQ ? 1.8f : 1.25f));
}

void AnalogEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float w = (float)getWidth();
    const float h = (float)getHeight();

    // EMBER FORGE: forged charcoal chassis, copper seams and hot amber light.
    g.fillAll(juce::Colour(0xff050708));
    auto shell = getLocalBounds().toFloat().reduced(6.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30251d), 0.0f, 0.0f,
                                           juce::Colour(0xff090d0f), w, h, false));
    g.fillRoundedRectangle(shell, 15.0f);
    g.setColour(juce::Colour(0xffb17643));
    g.drawRoundedRectangle(shell, 15.0f, 1.25f);
    g.setColour(juce::Colour(0xffffa33b).withAlpha(0.5f));
    g.drawLine(18.0f, 92.0f * h / 950.0f, w - 18.0f, 92.0f * h / 950.0f, 1.2f);

    // Heat channel and engraved fasteners form the visual signature.
    juce::Path heatLine;
    heatLine.startNewSubPath(18.0f, 12.0f);
    heatLine.lineTo(w * 0.34f, 12.0f);
    heatLine.lineTo(w * 0.355f, 16.0f);
    heatLine.lineTo(w * 0.62f, 16.0f);
    heatLine.lineTo(w * 0.635f, 12.0f);
    heatLine.lineTo(w - 18.0f, 12.0f);
    g.setColour(juce::Colour(0xffff7a21).withAlpha(0.7f));
    g.strokePath(heatLine, juce::PathStrokeType(1.3f));

    // Seven individual filter modules.
    for (size_t i = 0; i < bands.size(); ++i)
    {
        if (bands[i] == nullptr)
            continue;
        auto card = bands[i]->title.getBounds().toFloat().expanded(6.0f, 7.0f);
        card.setBottom(juce::jmin(card.getBottom() + 270.0f * (h / 950.0f), h - 17.0f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff393027), card.getX(), card.getY(),
                                               juce::Colour(0xff111416), card.getRight(), card.getBottom(), false));
        g.fillRoundedRectangle(card, 8.0f);
        g.setColour(juce::Colour(0xffa56e3d));
        g.drawRoundedRectangle(card, 8.0f, 1.0f);
        g.setColour(juce::Colour(0xffffa33b).withAlpha(0.72f));
        g.drawLine(card.getX() + 8.0f, card.getY() + 27.0f,
                   card.getRight() - 8.0f, card.getY() + 27.0f, 1.0f);
        g.setColour(juce::Colour(0xffd0a276).withAlpha(0.75f));
        g.fillEllipse(card.getX() + 5.0f, card.getY() + 5.0f, 3.2f, 3.2f);
        g.fillEllipse(card.getRight() - 8.2f, card.getY() + 5.0f, 3.2f, 3.2f);
        g.setColour(juce::Colour(0xffff8b2c).withAlpha(0.16f));
        g.fillRoundedRectangle(card.reduced(5.0f).withHeight(3.0f), 1.5f);
    }

    auto analogCard = driveLabel.getBounds().getUnion(saturationLabel.getBounds())
        .getUnion(outputLabel.getBounds()).getUnion(analogToggle.getBounds())
        .toFloat().expanded(13.0f, 10.0f);
    analogCard.setBottom(juce::jmin(analogCard.getBottom() + 115.0f * (h / 950.0f), h - 16.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff36271d), analogCard.getX(), analogCard.getY(),
                                           juce::Colour(0xff0c1012), analogCard.getRight(), analogCard.getBottom(), false));
    g.fillRoundedRectangle(analogCard, 10.0f);
    g.setColour(juce::Colour(0xffb17643));
    g.drawRoundedRectangle(analogCard, 10.0f, 1.15f);

    auto presetCard = presetLabel.getBounds().getUnion(presetSelector.getBounds())
        .getUnion(loadPresetButton.getBounds()).getUnion(savePresetButton.getBounds())
        .getUnion(presetStatus.getBounds()).toFloat().expanded(13.0f, 10.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30251d), presetCard.getX(), presetCard.getY(),
                                           juce::Colour(0xff0b0f11), presetCard.getRight(), presetCard.getBottom(), false));
    g.fillRoundedRectangle(presetCard, 10.0f);
    g.setColour(juce::Colour(0xffb17643));
    g.drawRoundedRectangle(presetCard, 10.0f, 1.15f);

    // The response graph sits inside a dark glass display with a copper rim.
    g.setColour(juce::Colour(0xff030607));
    g.fillRoundedRectangle(graphBounds.expanded(3.0f), 9.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff152024), graphBounds.getX(), graphBounds.getY(),
                                           juce::Colour(0xff05090b), graphBounds.getRight(), graphBounds.getBottom(), false));
    g.fillRoundedRectangle(graphBounds, 7.0f);
    g.setColour(juce::Colour(0xffffa33b).withAlpha(0.9f));
    g.drawRoundedRectangle(graphBounds, 7.0f, 1.3f);

    g.setColour(juce::Colour(0xffd29a66).withAlpha(0.65f));
    g.fillEllipse(15.0f, h - 18.0f, 4.0f, 4.0f);
    g.fillEllipse(w - 19.0f, h - 18.0f, 4.0f, 4.0f);

    // Logarithmic frequency grid and dB grid.
    const double frequencies[] { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0,
                                  2000.0, 5000.0, 10000.0, 20000.0 };
    g.setFont(10.0f);
    for (const auto frequency : frequencies)
    {
        const auto proportion = std::log(frequency / minFrequency) / std::log(maxFrequency / minFrequency);
        const auto x = graphBounds.getX() + (float)proportion * graphBounds.getWidth();
        g.setColour(juce::Colour(0xff273236));
        g.drawVerticalLine((int)x, graphBounds.getY(), graphBounds.getBottom());
        g.setColour(muted);
        juce::String label;
        if (frequency >= 1000.0)
            label = juce::String(frequency / 1000.0, frequency == 1000.0 ? 0 : 1) + "k";
        else
            label = juce::String((int)frequency);
        g.drawText(label, (int)x - 22, (int)graphBounds.getBottom() + 3, 44, 15, juce::Justification::centred);
    }

    for (int db = -18; db <= 18; db += 6)
    {
        const auto y = graphYForDb((float)db, graphBounds);
        g.setColour(db == 0 ? juce::Colour(0xff586468) : juce::Colour(0xff273236));
        g.drawHorizontalLine((int)y, graphBounds.getX(), graphBounds.getRight());
        g.setColour(muted);
        g.drawText(juce::String(db), 12, (int)y - 7, 25, 14, juce::Justification::centredRight);
    }

    // Input spectrum is muted teal; post-EQ spectrum is gold.
    drawSpectrum(g, false, inputSpectrumColour.withAlpha(0.58f));
    drawSpectrum(g, true, gold.withAlpha(0.75f));

    // Calculate the combined frequency response from the actual filter coefficient sets.
    std::array<double, curvePoints> frequenciesHz {};
    std::array<double, curvePoints> responseDb {};
    for (int i = 0; i < curvePoints; ++i)
    {
        const auto proportion = (double)i / (curvePoints - 1);
        frequenciesHz[(size_t)i] = minFrequency * std::pow(maxFrequency / minFrequency, proportion);
    }
    processor.calculateEQResponse(frequenciesHz.data(), responseDb.data(), responseDb.size());

    juce::Path responsePath;
    for (int i = 0; i < curvePoints; ++i)
    {
        const auto x = graphBounds.getX() + graphBounds.getWidth() * (float)i / (curvePoints - 1);
        const auto y = graphYForDb((float)responseDb[(size_t)i], graphBounds);
        if (i == 0)
            responsePath.startNewSubPath(x, y);
        else
            responsePath.lineTo(x, y);
    }

    g.setColour(juce::Colour(0x44ffb83f));
    auto fill = responsePath;
    fill.lineTo(graphBounds.getRight(), graphYForDb(0.0f, graphBounds));
    fill.lineTo(graphBounds.getX(), graphYForDb(0.0f, graphBounds));
    fill.closeSubPath();
    g.fillPath(fill);

    g.setColour(juce::Colour(0xffffbf72));
    g.strokePath(responsePath, juce::PathStrokeType(3.0f));

    // Draggable band handles.
    for (int band = 0; band < 7; ++band)
    {
        const auto point = graphPointForBand(band);
        const bool enabled = parameterValue(ids[band] + "ON") >= 0.5f;
        const auto radius = (band == selectedBand) ? 8.0f : 6.0f;
        g.setColour(enabled ? gold : muted);
        g.fillEllipse(point.x - radius, point.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(background);
        g.drawEllipse(point.x - radius, point.y - radius, radius * 2.0f, radius * 2.0f, 2.0f);
    }

    // Compact legend.
    g.setFont(11.0f);
    g.setColour(inputSpectrumColour);
    g.fillEllipse(graphBounds.getX() + 12.0f, graphBounds.getY() + 12.0f, 8.0f, 8.0f);
    g.setColour(text);
    g.drawText("INPUT", (int)graphBounds.getX() + 25, (int)graphBounds.getY() + 7, 55, 18, juce::Justification::centredLeft);
    g.setColour(gold);
    g.fillEllipse(graphBounds.getX() + 82.0f, graphBounds.getY() + 12.0f, 8.0f, 8.0f);
    g.setColour(text);
    g.drawText("OUTPUT", (int)graphBounds.getX() + 95, (int)graphBounds.getY() + 7, 65, 18, juce::Justification::centredLeft);
    g.setColour(muted);
    g.drawText("DRAG NODES TO SHAPE EQ", (int)graphBounds.getRight() - 230,
               (int)graphBounds.getY() + 7, 215, 18, juce::Justification::centredRight);
}

void AnalogEQAudioProcessorEditor::resized()
{
    // All geometry is defined on a 1280 x 950 design canvas and scaled to the host window.
    // The minimum size keeps labels and rotary value fields readable on smaller displays.
    const float sx = (float) getWidth() / 1280.0f;
    const float sy = (float) getHeight() / 950.0f;
    const auto px = [sx](float value) { return juce::roundToInt(value * sx); };
    const auto py = [sy](float value) { return juce::roundToInt(value * sy); };
    const auto set = [&](juce::Component& component, float x, float y, float width, float height)
    {
        component.setBounds(px(x), py(y), px(width), py(height));
    };

    set(brand, 36, 18, 600, 24);
    set(productName, 36, 47, 420, 52);
    set(tuningSetupLabel, 500, 101, 715, 15);
    set(instrumentSelector, 500, 118, 155, 27);
    set(stringCountSelector, 663, 118, 105, 27);
    set(tuningSelector, 776, 118, 439, 27);
    set(tuningInfo, 500, 147, 715, 17);

    set(graphLegend, 42, 158, 300, 20);
    graphBounds = { 42.0f * sx, 180.0f * sy,
                    (float) getWidth() - 84.0f * sx, 250.0f * sy };

    const int left = px(28);
    const int gap = px(8);
    const int width = (getWidth() - left * 2 - gap * 6) / 7;

    for (int i = 0; i < 7; ++i)
    {
        if (bands[(size_t)i] == nullptr)
            continue;

        auto& b = *bands[(size_t)i];
        const int x = left + i * (width + gap);
        b.title.setBounds(x, py(455), width, py(22));

        if (i == 0 || i == 6)
        {
            const int knobWidth = px(100);
            const int knobX = x + (width - knobWidth) / 2;
            b.frequencyCaption.setBounds(knobX, py(478), knobWidth, py(14));
            b.frequency.setBounds(knobX, py(492), knobWidth, py(130));
            b.gainCaption.setBounds(0, 0, 0, 0);
            b.gain.setBounds(0, 0, 0, 0);
            b.qCaption.setBounds(0, 0, 0, 0);
            b.q.setBounds(0, 0, 0, 0);
        }
        else
        {
            const int small = (width - px(8)) / 2;
            b.frequencyCaption.setBounds(x, py(478), small, py(14));
            b.gainCaption.setBounds(x + small + px(8), py(478), small, py(14));
            b.frequency.setBounds(x, py(492), small, py(128));
            b.gain.setBounds(x + small + px(8), py(492), small, py(128));
            const int qWidth = px(100);
            const int qX = x + (width - qWidth) / 2;
            b.qCaption.setBounds(qX, py(615), qWidth, py(14));
            b.q.setBounds(qX, py(629), qWidth, py(110));
        }
    }

    set(driveLabel, 35, 758, 125, 20);
    set(saturationLabel, 170, 758, 125, 20);
    set(outputLabel, 305, 758, 125, 20);
    set(driveSlider, 30, 777, 135, 120);
    set(saturationSlider, 165, 777, 135, 120);
    set(outputSlider, 300, 777, 135, 120);
    set(analogToggle, 455, 815, 190, 30);

    set(presetLabel, 680, 752, 400, 22);
    set(presetSelector, 680, 780, 260, 34);
    set(loadPresetButton, 950, 780, 120, 34);
    set(savePresetButton, 1080, 780, 155, 34);
    set(presetStatus, 680, 824, 560, 34);
    set(footer, 380, 915, 520, 22);
}

void AnalogEQAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    if (!graphBounds.contains(event.position))
        return;

    float nearestDistance = 25.0f;
    selectedBand = -1;

    for (int band = 0; band < 7; ++band)
    {
        const auto point = graphPointForBand(band);
        const auto distance = point.getDistanceFrom(event.position);
        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            selectedBand = band;
        }
    }

    if (selectedBand < 0)
        return;

    draggedFrequency = processor.parameters.getParameter(ids[selectedBand] + "FREQ");
    draggedGain = (selectedBand == 0 || selectedBand == 6)
        ? nullptr : processor.parameters.getParameter(ids[selectedBand] + "GAIN");

    if (draggedFrequency != nullptr)
        draggedFrequency->beginChangeGesture();
    if (draggedGain != nullptr)
        draggedGain->beginChangeGesture();

    mouseDrag(event);
}

void AnalogEQAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event)
{
    if (selectedBand < 0 || !graphBounds.contains(event.position))
        return;

    const auto sr = processor.getAnalysisSampleRate();
    auto frequency = frequencyFromGraphX(event.position.x);
    if (sr > 0.0)
        frequency = juce::jmin(frequency, (float)(sr * 0.45));

    setParameterFromGesture(draggedFrequency, frequency);
    if (draggedGain != nullptr)
        setParameterFromGesture(draggedGain, gainFromGraphY(event.position.y));

    repaint();
}

void AnalogEQAudioProcessorEditor::mouseUp(const juce::MouseEvent&)
{
    if (draggedFrequency != nullptr)
        draggedFrequency->endChangeGesture();
    if (draggedGain != nullptr)
        draggedGain->endChangeGesture();

    draggedFrequency = nullptr;
    draggedGain = nullptr;
}

void AnalogEQAudioProcessorEditor::refreshTuningSelector()
{
    const int instrument = juce::roundToInt(parameterValue("INSTRUMENT"));
    int stringChoice = juce::roundToInt(parameterValue("STRINGCOUNT"));

    // Electric guitar tuning presets start at six strings; bass profiles cover 4–9.
    const int minimumStringChoice = (instrument == 0 ? 2 : 0);
    if (stringChoice < minimumStringChoice || stringChoice > 5)
    {
        stringChoice = minimumStringChoice;
        setParameterFromGesture(processor.parameters.getParameter("STRINGCOUNT"),
                                static_cast<float>(stringChoice));
    }

    const int stringCount = stringChoice + 4;
    instrumentSelector.setSelectedId(instrument + 1, juce::dontSendNotification);

    stringCountSelector.clear(juce::dontSendNotification);
    const int firstStringCount = instrument == 0 ? 6 : 4;
    for (int count = firstStringCount; count <= 9; ++count)
        stringCountSelector.addItem(juce::String(count) + " strings", count - 3);
    stringCountSelector.setSelectedId(stringChoice + 1, juce::dontSendNotification);

    tuningSelector.clear(juce::dontSendNotification);
    const auto tunings = AnalogEQAudioProcessor::getTuningOptions(instrument, stringCount);
    int firstGlobalTuning = -1;

    for (int option = 0; option < tunings.size(); ++option)
    {
        const auto globalIndex = AnalogEQAudioProcessor::getTuningIndexForOption(
            instrument, stringCount, option);
        if (globalIndex >= 0)
        {
            if (firstGlobalTuning < 0)
                firstGlobalTuning = globalIndex;
            tuningSelector.addItem(tunings[option], globalIndex + 1);
        }
    }

    int selectedTuning = juce::roundToInt(parameterValue("TUNING"));
    const bool currentTuningIsValid = selectedTuning >= 0
        && selectedTuning < 30
        && tuningSelector.indexOfItemId(selectedTuning + 1) >= 0;

    if (!currentTuningIsValid && firstGlobalTuning >= 0)
    {
        selectedTuning = firstGlobalTuning;
        setParameterFromGesture(processor.parameters.getParameter("TUNING"),
                                static_cast<float>(selectedTuning));
    }

    if (selectedTuning >= 0 && tuningSelector.indexOfItemId(selectedTuning + 1) >= 0)
        tuningSelector.setSelectedId(selectedTuning + 1, juce::dontSendNotification);
    else
        tuningSelector.setSelectedId(0, juce::dontSendNotification);

    tuningInfo.setText(AnalogEQAudioProcessor::getTuningSummary(selectedTuning),
                       juce::dontSendNotification);

    lastInstrument = instrument;
    lastStringChoice = stringChoice;
    lastTuningChoice = selectedTuning;
}

void AnalogEQAudioProcessorEditor::timerCallback()
{
    const int instrument = juce::roundToInt(parameterValue("INSTRUMENT"));
    const int stringChoice = juce::roundToInt(parameterValue("STRINGCOUNT"));
    const int tuningChoice = juce::roundToInt(parameterValue("TUNING"));

    if (instrument != lastInstrument || stringChoice != lastStringChoice
        || tuningChoice != lastTuningChoice)
        refreshTuningSelector();

    repaint();
}
