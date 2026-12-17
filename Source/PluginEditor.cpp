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
    const bool active = button.getToggleState();

    // Narrow band switches use a compact illuminated power glyph.
    if (bounds.getWidth() < 55.0f)
    {
        const float diameter = juce::jmin(18.0f, bounds.getHeight() - 2.0f);
        const auto centre = bounds.getCentre();
        const auto circle = juce::Rectangle<float>(centre.x - diameter * 0.5f,
                                                     centre.y - diameter * 0.5f,
                                                     diameter, diameter);
        if (active)
        {
            g.setColour(juce::Colour(0xffff8c28).withAlpha(0.18f));
            g.fillEllipse(circle.expanded(3.0f));
        }
        g.setColour(active ? juce::Colour(0xffffa33b) : juce::Colour(0xff78685a));
        g.drawEllipse(circle, 1.6f);
        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y, diameter * 0.28f, diameter * 0.28f,
                          0.0f, juce::MathConstants<float>::pi * 0.18f,
                          juce::MathConstants<float>::pi * 1.82f, true);
        g.strokePath(arc, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
        g.drawLine(centre.x, circle.getY() - 1.0f, centre.x, centre.y - diameter * 0.03f, 1.8f);
        if (isMouseOverButton || isButtonDown)
        {
            g.setColour(juce::Colour(0xffffd09a).withAlpha(0.55f));
            g.drawEllipse(circle.expanded(2.5f), 1.0f);
        }
        return;
    }

    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.setColour(juce::Colour(0xffe6d5c1));
    g.drawFittedText(button.getButtonText(), bounds.withRight(bounds.getRight() - 48.0f).toNearestInt(),
                     juce::Justification::centredLeft, 1);

    auto switchBounds = juce::Rectangle<float>(bounds.getRight() - 39.0f,
                                                bounds.getCentreY() - 9.0f, 34.0f, 18.0f);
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
    setResizeLimits(1100, 710, 1900, 1225);
    processor.setAnalysisEnabled(true);

    brand.setText("MIKETHEGRIND AUDIO", juce::dontSendNotification);
    brand.setColour(juce::Label::textColourId, juce::Colour(0xffffb35c));
    brand.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
    addAndMakeVisible(brand);

    productName.setText("ANALOG EQ", juce::dontSendNotification);
    productName.setColour(juce::Label::textColourId, text);
    productName.setFont(juce::Font(juce::FontOptions(34.0f).withStyle("Bold")));
    addAndMakeVisible(productName);

    graphLegend.setText("LIVE SPECTRUM  /  EQ RESPONSE", juce::dontSendNotification);
    graphLegend.setColour(juce::Label::textColourId, muted);
    graphLegend.setFont(juce::Font(11.0f, juce::Font::bold));
    addAndMakeVisible(graphLegend);

    suggestEQToggle.setLookAndFeel(&emberLookAndFeel);
    suggestEQToggle.setButtonText("EQ SUGGESTION");
    suggestEQToggle.setColour(juce::ToggleButton::textColourId, text);
    suggestEQToggle.setTooltip("Show a suggested corrective EQ contour based on the incoming spectrum. It does not change your EQ settings.");
    addAndMakeVisible(suggestEQToggle);
    suggestEQToggle.onClick = [this]
    {
        suggestionAvailable = false;
        suggestionUpdateCounter = 0;
        if (suggestEQToggle.getToggleState())
            updateSuggestedEQ();
        suggestEQApplyButton.setEnabled(suggestionAvailable);
        repaint(graphBounds.toNearestInt());
    };

    suggestEQApplyButton.setLookAndFeel(&emberLookAndFeel);
    suggestEQApplyButton.setEnabled(false);
    suggestEQApplyButton.setTooltip("Apply the suggested correction to the five gain-capable EQ bands. Filter cutoffs and Analog Character remain unchanged.");
    addAndMakeVisible(suggestEQApplyButton);
    suggestEQApplyButton.onClick = [this] { applySuggestedEQ(); };

    // Instrument, string-count and tuning selectors are serialized APVTS choices.
    tuningSetupLabel.setText("INSTRUMENT", juce::dontSendNotification);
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

    footer.setText("ANALOG CHARACTER", juce::dontSendNotification);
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

        b.enabled.setLookAndFeel(&emberLookAndFeel);
        b.enabled.setButtonText("");
        b.enabled.setTooltip("Enable or bypass this EQ band.");
        addAndMakeVisible(b.enabled);
        b.enabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processor.parameters, ids[i] + "ON", b.enabled);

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

        b.frequency.setTextValueSuffix(" Hz");
        b.frequency.setNumDecimalPlacesToDisplay(0);
        b.gain.setTextValueSuffix(" dB");
        b.gain.setNumDecimalPlacesToDisplay(1);
        b.q.setNumDecimalPlacesToDisplay(2);
        b.q.setSliderStyle(juce::Slider::LinearHorizontal);
        b.q.setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 18);
        b.q.setColour(juce::Slider::trackColourId, juce::Colour(0xff9a5c2f));
        b.q.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff080a0b));

        b.frequencyCaption.setText(i == 0 || i == 6 ? "CUTOFF" : "FREQUENCY",
                                   juce::dontSendNotification);
        b.gainCaption.setText("GAIN", juce::dontSendNotification);
        b.qCaption.setText("Q", juce::dontSendNotification);

        b.frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[i] + "FREQ", b.frequency);
        b.gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[i] + "GAIN", b.gain);
        b.qAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[i] + "Q", b.q);
    }

    analogToggle.setLookAndFeel(&emberLookAndFeel);
    analogToggle.setButtonText("ANALOG ENABLED");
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
    driveSlider.setTextValueSuffix(" %");
    saturationSlider.setTextValueSuffix(" %");
    outputSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(driveSlider);
    addAndMakeVisible(saturationSlider);
    addAndMakeVisible(outputSlider);

    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "DRIVE", driveSlider);
    saturationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "SATURATION", saturationSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "OUTPUT", outputSlider);

    presetLabel.setText("PRESET LIBRARY", juce::dontSendNotification);
    presetLabel.setColour(juce::Label::textColourId, gold);
    presetLabel.setFont(juce::Font(12.0f, juce::Font::bold));
    addAndMakeVisible(presetLabel);

    const auto factoryCategories = AnalogEQAudioProcessor::getFactoryPresetCategories();
    for (int i = 0; i < factoryCategories.size(); ++i)
        presetCategorySelector.addItem(factoryCategories[i], i + 1);

    presetCategorySelector.setSelectedId(5, juce::dontSendNotification); // Mix is a useful neutral starting group.
    presetCategorySelector.setLookAndFeel(&emberLookAndFeel);
    presetCategorySelector.setColour(juce::ComboBox::backgroundColourId, panel);
    presetCategorySelector.setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(presetCategorySelector);

    presetSelector.setLookAndFeel(&emberLookAndFeel);
    presetSelector.setColour(juce::ComboBox::backgroundColourId, panel);
    presetSelector.setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(presetSelector);
    refreshFactoryPresetSelector();
    const int initialPreset = AnalogEQAudioProcessor::getFactoryPresetIndexForCategoryOption(4, 0);
    if (initialPreset >= 0)
        presetSelector.setSelectedId(initialPreset + 1, juce::dontSendNotification);

    presetCategorySelector.onChange = [this] { refreshFactoryPresetSelector(); };
    presetSelector.onChange = [this]
    {
        const auto selectedID = presetSelector.getSelectedId();
        if (selectedID > 0)
        {
            const int presetIndex = selectedID - 1;
            processor.loadFactoryPreset(presetIndex);
            presetStatus.setText("FACTORY: " + presetSelector.getText() + "  —  "
                + AnalogEQAudioProcessor::getFactoryPresetDescription(presetIndex),
                juce::dontSendNotification);
        }
    };

    for (auto* button : { &previousPresetButton, &nextPresetButton, &savePresetButton, &loadPresetButton, &suggestEQApplyButton })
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

    previousPresetButton.onClick = [this]
    {
        const int count = presetSelector.getNumItems();
        if (count > 0)
        {
            const int current = presetSelector.getSelectedItemIndex();
            presetSelector.setSelectedItemIndex(current < 0 ? count - 1 : (current + count - 1) % count);
        }
    };

    nextPresetButton.onClick = [this]
    {
        const int count = presetSelector.getNumItems();
        if (count > 0)
        {
            const int current = presetSelector.getSelectedItemIndex();
            presetSelector.setSelectedItemIndex(current < 0 ? 0 : (current + 1) % count);
        }
    };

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
    setSize(1370, 885);
    updateEQResponseCacheIfNeeded();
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
    const auto clamped = juce::jlimit(-18.0f, 18.0f, db);
    return bounds.getBottom() - ((clamped + 18.0f) / 36.0f) * bounds.getHeight();
}

void AnalogEQAudioProcessorEditor::refreshFactoryPresetSelector()
{
    const int categoryIndex = presetCategorySelector.getSelectedId() - 1;
    const auto presetNames = AnalogEQAudioProcessor::getFactoryPresetNames(categoryIndex);

    presetSelector.clear(juce::dontSendNotification);
    for (int option = 0; option < presetNames.size(); ++option)
    {
        const int globalIndex = AnalogEQAudioProcessor::getFactoryPresetIndexForCategoryOption(
            categoryIndex, option);
        if (globalIndex >= 0)
            presetSelector.addItem(presetNames[option], globalIndex + 1);
    }

    presetSelector.setSelectedId(0, juce::dontSendNotification);
    presetStatus.setText(juce::String(presetNames.size()) + " factory presets in "
        + presetCategorySelector.getText() + " — choose a preset.",
        juce::dontSendNotification);
}

void AnalogEQAudioProcessorEditor::updateEQResponseCacheIfNeeded()
{
    std::array<float, 28> currentParameters {};
    for (int band = 0; band < 7; ++band)
    {
        const auto offset = (size_t)band * 4;
        currentParameters[offset] = parameterValue(ids[band] + "FREQ");
        currentParameters[offset + 1] = parameterValue(ids[band] + "GAIN");
        currentParameters[offset + 2] = parameterValue(ids[band] + "Q");
        currentParameters[offset + 3] = parameterValue(ids[band] + "ON");
    }

    const auto sampleRate = processor.getAnalysisSampleRate();
    bool changed = !eqResponseCacheValid || sampleRate != cachedEqSampleRate;
    for (size_t i = 0; i < currentParameters.size() && !changed; ++i)
        changed = currentParameters[i] != cachedEqParameterValues[i];

    if (!changed)
        return;

    const double logFrequencyRange = std::log(maxFrequency / minFrequency);
    for (int point = 0; point < curvePoints; ++point)
    {
        const auto proportion = (double)point / (curvePoints - 1);
        responseFrequenciesHz[(size_t)point] = minFrequency * std::exp(logFrequencyRange * proportion);
    }

    processor.calculateEQResponse(responseFrequenciesHz.data(), responseDbCache.data(),
                                   responseDbCache.size());
    cachedEqParameterValues = currentParameters;
    cachedEqSampleRate = sampleRate;
    eqResponseCacheValid = true;
}

float AnalogEQAudioProcessorEditor::getCachedResponseAtFrequency(float frequency) const
{
    if (!eqResponseCacheValid)
        return 0.0f;

    const auto safeFrequency = juce::jlimit((float)minFrequency, (float)maxFrequency, frequency);
    const auto proportion = std::log((double)safeFrequency / minFrequency)
                          / std::log(maxFrequency / minFrequency);
    const auto position = juce::jlimit(0.0, (double)(curvePoints - 1),
                                       proportion * (curvePoints - 1));
    const auto lower = (int)std::floor(position);
    const auto upper = juce::jmin(lower + 1, curvePoints - 1);
    const auto blend = position - lower;
    return (float)(responseDbCache[(size_t)lower]
                 + (responseDbCache[(size_t)upper] - responseDbCache[(size_t)lower]) * blend);
}

void AnalogEQAudioProcessorEditor::updateSuggestedEQ()
{
    if (!suggestEQToggle.getToggleState())
    {
        suggestionAvailable = false;
        return;
    }

    const auto sampleRate = processor.getAnalysisSampleRate();
    if (sampleRate <= 0.0 || processor.getInputMeterDb() <= -58.0f)
    {
        suggestionAvailable = false;
        return;
    }

    std::array<float, curvePoints> measuredDb {};
    std::array<float, curvePoints> smoothedDb {};
    std::array<float, curvePoints> residualDb {};

    const double logFrequencyRange = std::log(maxFrequency / minFrequency);
    for (int point = 0; point < curvePoints; ++point)
    {
        const auto proportion = (double)point / (curvePoints - 1);
        const auto frequency = minFrequency * std::exp(logFrequencyRange * proportion);
        const auto fractionalBin = frequency * AnalogEQAudioProcessor::fftSize / sampleRate;
        const auto bin = juce::jlimit(1.0, (double)(AnalogEQAudioProcessor::fftBins - 1), fractionalBin);
        const auto lowerBin = (int)std::floor(bin);
        const auto upperBin = juce::jmin(lowerBin + 1, AnalogEQAudioProcessor::fftBins - 1);
        const auto blend = (float)(bin - lowerBin);
        const auto lower = processor.getSpectrumMagnitude(false, lowerBin);
        const auto upper = processor.getSpectrumMagnitude(false, upperBin);
        const auto magnitude = juce::jmax(1.0e-7f, lower + (upper - lower) * blend);
        measuredDb[(size_t)point] = juce::Decibels::gainToDecibels(magnitude, -90.0f);
    }

    // Smooth over roughly one-third octave before estimating broad tonal irregularities.
    constexpr int envelopeRadius = 4;
    for (int point = 0; point < curvePoints; ++point)
    {
        float weightedSum = 0.0f;
        float weightTotal = 0.0f;
        for (int offset = -envelopeRadius; offset <= envelopeRadius; ++offset)
        {
            const int index = point + offset;
            if (index < 0 || index >= curvePoints)
                continue;
            const float weight = (float)(envelopeRadius + 1 - std::abs(offset));
            weightedSum += measuredDb[(size_t)index] * weight;
            weightTotal += weight;
        }
        smoothedDb[(size_t)point] = weightedSum / juce::jmax(1.0f, weightTotal);
    }

    // Preserve the broad spectral tilt and suggest corrections only for local excesses or dips.
    double meanX = 0.0;
    double meanY = 0.0;
    for (int point = 0; point < curvePoints; ++point)
    {
        const auto frequency = responseFrequenciesHz[(size_t)point];
        const auto octavePosition = std::log2(juce::jmax(1.0, frequency) / 1000.0);
        meanX += octavePosition;
        meanY += smoothedDb[(size_t)point];
    }
    meanX /= curvePoints;
    meanY /= curvePoints;

    double covariance = 0.0;
    double variance = 0.0;
    for (int point = 0; point < curvePoints; ++point)
    {
        const auto octavePosition = std::log2(juce::jmax(1.0, responseFrequenciesHz[(size_t)point]) / 1000.0);
        const auto centredX = octavePosition - meanX;
        covariance += centredX * (smoothedDb[(size_t)point] - meanY);
        variance += centredX * centredX;
    }
    const auto slope = variance > 0.0 ? covariance / variance : 0.0;

    for (int point = 0; point < curvePoints; ++point)
    {
        const auto octavePosition = std::log2(juce::jmax(1.0, responseFrequenciesHz[(size_t)point]) / 1000.0);
        const auto broadTrend = meanY + slope * (octavePosition - meanX);
        residualDb[(size_t)point] = (float)(broadTrend - smoothedDb[(size_t)point]);
    }

    // A final wide smoothing keeps the suggested contour realistic for a seven-band EQ.
    constexpr int correctionRadius = 7;
    for (int point = 0; point < curvePoints; ++point)
    {
        float weightedSum = 0.0f;
        float weightTotal = 0.0f;
        for (int offset = -correctionRadius; offset <= correctionRadius; ++offset)
        {
            const int index = point + offset;
            if (index < 0 || index >= curvePoints)
                continue;
            const float weight = (float)(correctionRadius + 1 - std::abs(offset));
            weightedSum += residualDb[(size_t)index] * weight;
            weightTotal += weight;
        }
        suggestedEqDb[(size_t)point] = juce::jlimit(-6.0f, 6.0f,
            weightedSum / juce::jmax(1.0f, weightTotal));
    }

    suggestionAvailable = true;
}

juce::Point<float> AnalogEQAudioProcessorEditor::graphPointForBand(int band) const
{
    const auto frequency = parameterValue(ids[band] + "FREQ");
    // The Butterworth cutoff handles sit at their actual -3 dB response point.
    const auto proportion = std::log(frequency / (float)minFrequency)
                          / std::log((float)(maxFrequency / minFrequency));
    const auto x = graphBounds.getX() + proportion * graphBounds.getWidth();
    const auto combinedResponseDb = getCachedResponseAtFrequency(frequency);
    const auto y = graphYForDb(combinedResponseDb, graphBounds);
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
    return juce::jlimit(-18.0f, 18.0f, -18.0f + proportion * 36.0f);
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

    const auto frequencyMultiplier = std::pow(maxFrequency / minFrequency,
                                               1.0 / (spectrumPoints - 1));
    double frequency = minFrequency;
    for (int point = 0; point < spectrumPoints; ++point)
    {
        const auto proportion = static_cast<double>(point) / (spectrumPoints - 1);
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
        frequency *= frequencyMultiplier;
    }

    g.setColour(colour);
    if (postEQ)
    {
        const float dashLengths[] { 4.0f, 3.0f };
        juce::Path dashedSpectrum;
        juce::PathStrokeType(1.65f).createDashedStroke(
            dashedSpectrum, spectrumPath, dashLengths, 2);
        g.fillPath(dashedSpectrum);
    }
    else
    {
        g.strokePath(spectrumPath, juce::PathStrokeType(2.2f));
    }
}

void AnalogEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float w = (float) getWidth();
    const float h = (float) getHeight();

    // EMBER FORGE chassis: layered forged graphite, brushed copper and hot amber.
    g.fillAll(juce::Colour(0xff050607));
    auto shell = getLocalBounds().toFloat().reduced(6.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff34271e), 0.0f, 0.0f,
                                           juce::Colour(0xff080c0e), w, h, false));
    g.fillRoundedRectangle(shell, 15.0f);
    g.setColour(juce::Colour(0xffa66d3f));
    g.drawRoundedRectangle(shell, 15.0f, 1.3f);

    // Original waveform wordmark icon.
    juce::Path brandWave;
    brandWave.startNewSubPath(28.0f, 43.0f);
    brandWave.lineTo(38.0f, 43.0f);
    brandWave.lineTo(44.0f, 27.0f);
    brandWave.lineTo(51.0f, 56.0f);
    brandWave.lineTo(58.0f, 34.0f);
    brandWave.lineTo(65.0f, 43.0f);
    brandWave.lineTo(73.0f, 43.0f);
    g.setColour(juce::Colour(0xffffa33b));
    g.strokePath(brandWave, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    // Header divider and a narrow heat trace.
    g.setColour(juce::Colour(0xffffa13b).withAlpha(0.58f));
    g.drawLine(18.0f, 170.0f * h / 1000.0f, w - 18.0f, 170.0f * h / 1000.0f, 1.2f);
    juce::Path heatTrace;
    heatTrace.startNewSubPath(18.0f, 13.0f);
    heatTrace.lineTo(w * 0.28f, 13.0f);
    heatTrace.lineTo(w * 0.295f, 17.0f);
    heatTrace.lineTo(w * 0.58f, 17.0f);
    heatTrace.lineTo(w * 0.595f, 13.0f);
    heatTrace.lineTo(w - 18.0f, 13.0f);
    g.setColour(juce::Colour(0xffff7824).withAlpha(0.78f));
    g.strokePath(heatTrace, juce::PathStrokeType(1.4f));

    g.setColour(juce::Colour(0xffffc17a));
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawFittedText("7-BAND EQUALIZER  /  ANALOG CHARACTER",
                     getLocalBounds().withTrimmedTop(58).withHeight(28),
                     juce::Justification::centred, 1);
    g.setColour(juce::Colour(0xffffc17a));
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("STRING COUNT", 45, 296, 165, 16, juce::Justification::centredLeft);
    g.drawText("TUNING", 45, 372, 165, 16, juce::Justification::centredLeft);

    // Instrument bay on the left.
    const auto instrumentBay = juce::Rectangle<float>(26.0f * w / 1550.0f,
        184.0f * h / 1000.0f, 198.0f * w / 1550.0f, 286.0f * h / 1000.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff33271f), instrumentBay.getX(), instrumentBay.getY(),
                                           juce::Colour(0xff0c1012), instrumentBay.getRight(), instrumentBay.getBottom(), false));
    g.fillRoundedRectangle(instrumentBay, 10.0f);
    g.setColour(juce::Colour(0xffa36a3c));
    g.drawRoundedRectangle(instrumentBay, 10.0f, 1.1f);

    // Simple original instrument motif engraved into the selector bay.
    juce::Path headstock;
    headstock.startNewSubPath(instrumentBay.getCentreX() - 13.0f, instrumentBay.getY() + 94.0f);
    headstock.lineTo(instrumentBay.getCentreX() - 3.0f, instrumentBay.getY() + 55.0f);
    headstock.lineTo(instrumentBay.getCentreX() + 14.0f, instrumentBay.getY() + 42.0f);
    headstock.lineTo(instrumentBay.getCentreX() + 27.0f, instrumentBay.getY() + 48.0f);
    headstock.lineTo(instrumentBay.getCentreX() + 19.0f, instrumentBay.getY() + 67.0f);
    headstock.lineTo(instrumentBay.getCentreX() + 3.0f, instrumentBay.getY() + 79.0f);
    g.setColour(juce::Colour(0xffffb76a).withAlpha(0.48f));
    g.strokePath(headstock, juce::PathStrokeType(2.0f));
    g.drawLine(instrumentBay.getCentreX() - 8.0f, instrumentBay.getY() + 83.0f,
               instrumentBay.getCentreX() + 20.0f, instrumentBay.getY() + 51.0f, 1.0f);

    // Individual seven-band control bays.
    for (size_t i = 0; i < bands.size(); ++i)
    {
        if (bands[i] == nullptr)
            continue;
        auto card = bands[i]->title.getBounds().toFloat()
            .getUnion(bands[i]->enabled.getBounds().toFloat()).expanded(6.0f, 7.0f);
        card.setBottom(juce::jmin(card.getBottom() + 270.0f * h / 1000.0f, h - 205.0f * h / 1000.0f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3b3028), card.getX(), card.getY(),
                                               juce::Colour(0xff101416), card.getRight(), card.getBottom(), false));
        g.fillRoundedRectangle(card, 8.0f);
        g.setColour(juce::Colour(0xffa36a3c));
        g.drawRoundedRectangle(card, 8.0f, 1.0f);
        g.setColour(juce::Colour(0xffffa13b).withAlpha(0.68f));
        g.drawLine(card.getX() + 8.0f, card.getY() + 28.0f,
                   card.getRight() - 8.0f, card.getY() + 28.0f, 1.0f);
        g.setColour(juce::Colour(0xffd0a276).withAlpha(0.8f));
        g.fillEllipse(card.getX() + 5.0f, card.getY() + 5.0f, 3.0f, 3.0f);
        g.fillEllipse(card.getRight() - 8.0f, card.getY() + 5.0f, 3.0f, 3.0f);
        if ((int)i == selectedBand)
        {
            g.setColour(juce::Colour(0xffff8c28).withAlpha(0.28f));
            g.drawRoundedRectangle(card.expanded(1.0f), 9.0f, 2.0f);
        }
    }

    // Lower analogue and output consoles.
    auto analogCard = juce::Rectangle<float>(235.0f * w / 1550.0f,
        790.0f * h / 1000.0f, 820.0f * w / 1550.0f, 190.0f * h / 1000.0f);
    auto outputCard = juce::Rectangle<float>(1070.0f * w / 1550.0f,
        790.0f * h / 1000.0f, 452.0f * w / 1550.0f, 190.0f * h / 1000.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff35271e), analogCard.getX(), analogCard.getY(),
                                           juce::Colour(0xff0b0f11), analogCard.getRight(), analogCard.getBottom(), false));
    g.fillRoundedRectangle(analogCard, 10.0f);
    g.setColour(juce::Colour(0xffa66d3f));
    g.drawRoundedRectangle(analogCard, 10.0f, 1.2f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff33271f), outputCard.getX(), outputCard.getY(),
                                           juce::Colour(0xff0a0e10), outputCard.getRight(), outputCard.getBottom(), false));
    g.fillRoundedRectangle(outputCard, 10.0f);
    g.setColour(juce::Colour(0xffa66d3f));
    g.drawRoundedRectangle(outputCard, 10.0f, 1.2f);

    // Decorative vacuum tubes: a purely visual signature, not a simulated DSP stage.
    const float tubeTop = analogCard.getY() + 48.0f;
    for (int tube = 0; tube < 3; ++tube)
    {
        const float tx = analogCard.getX() + 42.0f + (float)tube * 43.0f;
        const auto glass = juce::Rectangle<float>(tx, tubeTop, 25.0f, analogCard.getHeight() - 72.0f);
        g.setColour(juce::Colour(0xffff8a2c).withAlpha(0.12f));
        g.fillRoundedRectangle(glass.expanded(5.0f, 4.0f), 12.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x66ffd39b), glass.getX(), glass.getY(),
                                               juce::Colour(0x22ff6819), glass.getRight(), glass.getBottom(), false));
        g.fillRoundedRectangle(glass, 9.0f);
        g.setColour(juce::Colour(0xffffc17a).withAlpha(0.9f));
        g.drawRoundedRectangle(glass, 9.0f, 1.0f);
        g.setColour(juce::Colour(0xffff9a35));
        g.drawLine(tx + 8.0f, glass.getY() + 13.0f, tx + 8.0f, glass.getBottom() - 13.0f, 1.2f);
        g.drawLine(tx + 17.0f, glass.getY() + 13.0f, tx + 17.0f, glass.getBottom() - 13.0f, 1.2f);
        g.fillEllipse(tx + 7.0f, glass.getBottom() - 13.0f, 11.0f, 7.0f);
    }

    // Analog signal trace between the two large character controls.
    juce::Path warmSignal;
    warmSignal.startNewSubPath(analogCard.getX() + 430.0f, analogCard.getY() + analogCard.getHeight() * 0.63f);
    warmSignal.cubicTo(analogCard.getX() + 460.0f, analogCard.getY() + analogCard.getHeight() * 0.35f,
                       analogCard.getX() + 485.0f, analogCard.getY() + analogCard.getHeight() * 0.85f,
                       analogCard.getX() + 515.0f, analogCard.getY() + analogCard.getHeight() * 0.58f);
    warmSignal.cubicTo(analogCard.getX() + 540.0f, analogCard.getY() + analogCard.getHeight() * 0.33f,
                       analogCard.getX() + 565.0f, analogCard.getY() + analogCard.getHeight() * 0.83f,
                       analogCard.getX() + 590.0f, analogCard.getY() + analogCard.getHeight() * 0.58f);
    g.setColour(juce::Colour(0xffff8a2c).withAlpha(0.85f));
    g.strokePath(warmSignal, juce::PathStrokeType(2.0f));

    // Frequency-response glass panel.
    g.setColour(juce::Colour(0xff020405));
    g.fillRoundedRectangle(graphBounds.expanded(3.0f), 9.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff142025), graphBounds.getX(), graphBounds.getY(),
                                           juce::Colour(0xff05090b), graphBounds.getRight(), graphBounds.getBottom(), false));
    g.fillRoundedRectangle(graphBounds, 7.0f);
    g.setColour(juce::Colour(0xffffa33b).withAlpha(0.88f));
    g.drawRoundedRectangle(graphBounds, 7.0f, 1.2f);

    // Logarithmic frequency and dB grid. Both the line and nodes use the same -18..+18 dB mapping.
    const double frequencies[] { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0,
                                  2000.0, 5000.0, 10000.0, 20000.0 };
    g.setFont(10.0f);
    for (const auto frequency : frequencies)
    {
        const auto proportion = std::log(frequency / minFrequency) / std::log(maxFrequency / minFrequency);
        const auto x = graphBounds.getX() + (float)proportion * graphBounds.getWidth();
        g.setColour(juce::Colour(0xff293338));
        g.drawVerticalLine((int)x, graphBounds.getY(), graphBounds.getBottom());
        g.setColour(muted);
        juce::String label;
        if (frequency >= 1000.0)
            label = juce::String(frequency / 1000.0, frequency == 1000.0 ? 0 : 1) + "k";
        else
            label = juce::String((int)frequency);
        g.drawText(label, (int)x - 22, (int)graphBounds.getBottom() + 3, 44, 15,
                   juce::Justification::centred);
    }

    for (int db = -18; db <= 18; db += 6)
    {
        const auto y = graphYForDb((float)db, graphBounds);
        g.setColour(db == 0 ? juce::Colour(0xff657278) : juce::Colour(0xff293338));
        g.drawHorizontalLine((int)y, graphBounds.getX(), graphBounds.getRight());
        g.setColour(muted);
        g.drawText(juce::String(db > 0 ? "+" : "") + juce::String(db), (int)graphBounds.getX() - 42,
                   (int)y - 7, 34, 14, juce::Justification::centredRight);
    }

    // Live input/output spectra are intentionally quieter than the EQ response.
    // Draw post-EQ first, then the brighter pre-EQ trace so it remains visible when the curves overlap.
    drawSpectrum(g, true, juce::Colour(0xffffb14d).withAlpha(0.72f));
    drawSpectrum(g, false, inputSpectrumColour.withAlpha(0.96f));

    // The cached EQ response is recalculated only when a band parameter or sample rate changes.
    juce::Path responsePath;
    if (eqResponseCacheValid)
    {
        for (int i = 0; i < curvePoints; ++i)
        {
            const auto x = graphBounds.getX() + graphBounds.getWidth() * (float)i / (curvePoints - 1);
            const auto y = graphYForDb((float)responseDbCache[(size_t)i], graphBounds);
            if (i == 0)
                responsePath.startNewSubPath(x, y);
            else
                responsePath.lineTo(x, y);
        }

        auto fill = responsePath;
        fill.lineTo(graphBounds.getRight(), graphYForDb(0.0f, graphBounds));
        fill.lineTo(graphBounds.getX(), graphYForDb(0.0f, graphBounds));
        fill.closeSubPath();
        g.setColour(juce::Colour(0x55ff8d24));
        g.fillPath(fill);
        g.setColour(juce::Colour(0xffffbd72));
        g.strokePath(responsePath, juce::PathStrokeType(2.7f));
    }

    // Advisory corrective contour derived from the incoming spectrum. It never writes parameters.
    if (suggestEQToggle.getToggleState() && suggestionAvailable)
    {
        juce::Path suggestionPath;
        for (int i = 0; i < curvePoints; ++i)
        {
            const auto x = graphBounds.getX() + graphBounds.getWidth() * (float)i / (curvePoints - 1);
            const auto y = graphYForDb(suggestedEqDb[(size_t)i], graphBounds);
            if (i == 0)
                suggestionPath.startNewSubPath(x, y);
            else
                suggestionPath.lineTo(x, y);
        }
        g.setColour(juce::Colour(0xffb69cff).withAlpha(0.96f));
        g.strokePath(suggestionPath, juce::PathStrokeType(2.3f));
    }

    // Draggable control handles.
    for (int band = 0; band < 7; ++band)
    {
        const auto point = graphPointForBand(band);
        const bool enabled = parameterValue(ids[band] + "ON") >= 0.5f;
        const auto radius = (band == selectedBand) ? 8.0f : 6.5f;
        g.setColour(enabled ? juce::Colour(0xffffb45b) : muted);
        g.fillEllipse(point.x - radius, point.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colour(0xff202629));
        g.drawEllipse(point.x - radius, point.y - radius, radius * 2.0f, radius * 2.0f, 1.7f);
        g.setColour(juce::Colours::white.withAlpha(0.9f));
        g.fillEllipse(point.x - 2.0f, point.y - 2.0f, 4.0f, 4.0f);
    }

    // Input / output peak meters: values are measured in the audio callback while the editor is open.
    const auto drawMeter = [&](float x, const juce::String& label, float valueDb)
    {
        const float meterY = graphBounds.getY() + 26.0f;
        const float meterH = graphBounds.getHeight() - 42.0f;
        const float meterW = 20.0f;
        const float clamped = juce::jlimit(-60.0f, 0.0f, valueDb);
        const float fillH = (clamped + 60.0f) / 60.0f * meterH;
        g.setColour(text);
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(label, (int)x - 4, (int)graphBounds.getY() + 4, 28, 16, juce::Justification::centred);
        g.setColour(juce::Colour(0xff030506));
        g.fillRoundedRectangle(x, meterY, meterW, meterH, 4.0f);
        g.setColour(juce::Colour(0xff57412e));
        g.drawRoundedRectangle(x, meterY, meterW, meterH, 4.0f, 1.0f);
        const auto meterFill = juce::Rectangle<float>(x + 3.0f, meterY + meterH - fillH,
                                                       meterW - 6.0f, fillH);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffffc466), meterFill.getX(), meterFill.getY(),
                                               juce::Colour(0xffe56c1c), meterFill.getX(), meterY + meterH, false));
        g.fillRoundedRectangle(meterFill, 2.0f);
        for (int mark = 0; mark <= 5; ++mark)
        {
            const float my = meterY + meterH - (float)mark * meterH / 5.0f;
            g.setColour(juce::Colour(0xff9d9186).withAlpha(0.45f));
            g.drawHorizontalLine((int)my, x + meterW + 2.0f, x + meterW + 7.0f);
        }
    };
    drawMeter(graphBounds.getRight() + 34.0f, "IN", processor.getInputMeterDb());
    drawMeter(graphBounds.getRight() + 76.0f, "OUT", processor.getOutputMeterDb());

    // Engraved legend and lower labels.
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.setColour(inputSpectrumColour);
    g.fillEllipse(graphBounds.getX() + 12.0f, graphBounds.getY() + 10.0f, 7.0f, 7.0f);
    g.setColour(text);
    g.drawText("INPUT", (int)graphBounds.getX() + 24, (int)graphBounds.getY() + 5, 48, 16,
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffffb14d));
    g.fillEllipse(graphBounds.getX() + 78.0f, graphBounds.getY() + 10.0f, 7.0f, 7.0f);
    g.setColour(text);
    g.drawText("OUTPUT", (int)graphBounds.getX() + 90, (int)graphBounds.getY() + 5, 58, 16,
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffffbd72));
    g.drawLine(graphBounds.getX() + 161.0f, graphBounds.getY() + 13.0f,
               graphBounds.getX() + 177.0f, graphBounds.getY() + 13.0f, 2.0f);
    g.setColour(text);
    g.drawText("EQ RESPONSE", (int)graphBounds.getX() + 182, (int)graphBounds.getY() + 5, 88, 16,
               juce::Justification::centredLeft);
    if (suggestEQToggle.getToggleState())
    {
        g.setColour(juce::Colour(0xffb69cff));
        g.drawLine(graphBounds.getX() + 279.0f, graphBounds.getY() + 13.0f,
                   graphBounds.getX() + 295.0f, graphBounds.getY() + 13.0f, 2.0f);
        g.setColour(text);
        g.drawText("SUGGESTION", (int)graphBounds.getX() + 300, (int)graphBounds.getY() + 5, 82, 16,
                   juce::Justification::centredLeft);
    }

    g.setColour(juce::Colour(0xffd39b69).withAlpha(0.7f));
    g.fillEllipse(15.0f, h - 18.0f, 4.0f, 4.0f);
    g.fillEllipse(w - 19.0f, h - 18.0f, 4.0f, 4.0f);
}

void AnalogEQAudioProcessorEditor::resized()
{
    // Proportional layout designed around the 1550 x 1000 reference image.
    const float sx = (float)getWidth() / 1550.0f;
    const float sy = (float)getHeight() / 1000.0f;
    const auto px = [sx](float value) { return juce::roundToInt(value * sx); };
    const auto py = [sy](float value) { return juce::roundToInt(value * sy); };
    const auto set = [&](juce::Component& component, float x, float y, float width, float height)
    {
        component.setBounds(px(x), py(y), px(width), py(height));
    };

    set(brand, 82, 22, 290, 40);
    set(productName, 590, 12, 390, 48);
    set(footer, 500, 796, 360, 20);

    set(presetLabel, 34, 88, 180, 18);
    set(previousPresetButton, 34, 108, 28, 36);
    set(presetCategorySelector, 66, 108, 150, 36);
    set(presetSelector, 226, 108, 330, 36);
    set(nextPresetButton, 560, 108, 28, 36);
    set(loadPresetButton, 594, 108, 72, 36);
    set(savePresetButton, 672, 108, 72, 36);
    set(presetStatus, 760, 108, 570, 36);

    set(tuningSetupLabel, 45, 193, 165, 20);
    set(instrumentSelector, 45, 242, 165, 33);
    set(stringCountSelector, 45, 318, 165, 33);
    set(tuningSelector, 45, 394, 165, 33);
    set(tuningInfo, 43, 432, 170, 35);

    set(graphLegend, 247, 178, 360, 20);
    set(suggestEQToggle, 1168, 177, 174, 24);
    set(suggestEQApplyButton, 1348, 175, 164, 28);
    graphBounds = { 270.0f * sx, 205.0f * sy,
                    1116.0f * sx, 245.0f * sy };

    const int left = px(237);
    const int right = px(1520);
    const int gap = px(9);
    const int bandWidth = (right - left - gap * 6) / 7;

    for (int i = 0; i < 7; ++i)
    {
        if (bands[(size_t)i] == nullptr)
            continue;

        auto& b = *bands[(size_t)i];
        const int x = left + i * (bandWidth + gap);
        b.title.setBounds(x + px(42), py(482), bandWidth - px(46), py(24));
        b.enabled.setBounds(x + px(5), py(483), px(38), py(22));

        const int frequencyWidth = juce::jmin(px(132), bandWidth - px(18));
        const int frequencyX = x + (bandWidth - frequencyWidth) / 2;
        b.frequencyCaption.setBounds(frequencyX, py(510), frequencyWidth, py(14));
        b.frequency.setBounds(frequencyX, py(522), frequencyWidth, py(128));

        if (i == 0 || i == 6)
        {
            b.gainCaption.setBounds(0, 0, 0, 0);
            b.gain.setBounds(0, 0, 0, 0);
        }
        else
        {
            const int gainWidth = juce::jmin(px(100), bandWidth - px(30));
            const int gainX = x + (bandWidth - gainWidth) / 2;
            b.gainCaption.setBounds(gainX, py(650), gainWidth, py(14));
            b.gain.setBounds(gainX, py(663), gainWidth, py(86));
        }

        b.qCaption.setBounds(x + px(12), py(753), px(22), py(24));
        b.q.setBounds(x + px(37), py(750), bandWidth - px(49), py(30));
    }

    set(driveLabel, 455, 820, 155, 20);
    set(driveSlider, 438, 837, 190, 132);
    set(saturationLabel, 660, 820, 170, 20);
    set(saturationSlider, 650, 837, 190, 132);
    set(analogToggle, 850, 818, 190, 32);

    set(outputLabel, 1210, 812, 160, 20);
    set(outputSlider, 1195, 830, 190, 143);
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
    {
        const auto desiredCurveDb = gainFromGraphY(event.position.y);
        const auto correctedGain = processor.calculateBandGainForResponse(
            selectedBand, frequency, desiredCurveDb);
        setParameterFromGesture(draggedGain, correctedGain);
    }

    updateEQResponseCacheIfNeeded();
    repaint(graphBounds.toNearestInt());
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
        && selectedTuning < AnalogEQAudioProcessor::getTuningCount()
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

float AnalogEQAudioProcessorEditor::getSuggestedCorrectionAtFrequency(float frequency) const
{
    if (!suggestionAvailable || frequency <= 0.0f)
        return 0.0f;

    const auto safeFrequency = juce::jlimit((float)minFrequency, (float)maxFrequency, frequency);
    const auto proportion = std::log((double)safeFrequency / minFrequency)
                          / std::log(maxFrequency / minFrequency);
    const auto position = juce::jlimit(0.0, (double)(curvePoints - 1),
                                       proportion * (curvePoints - 1));
    const auto lower = (int)std::floor(position);
    const auto upper = juce::jmin(lower + 1, curvePoints - 1);
    const auto blend = (float)(position - lower);
    return suggestedEqDb[(size_t)lower]
         + (suggestedEqDb[(size_t)upper] - suggestedEqDb[(size_t)lower]) * blend;
}

void AnalogEQAudioProcessorEditor::applySuggestedEQ()
{
    if (!suggestEQToggle.getToggleState())
        return;

    updateSuggestedEQ();
    suggestEQApplyButton.setEnabled(suggestionAvailable);
    if (!suggestionAvailable)
    {
        presetStatus.setText("Play audio to capture an input spectrum before applying the suggestion.",
                             juce::dontSendNotification);
        return;
    }

    updateEQResponseCacheIfNeeded();
    int appliedBands = 0;

    // Apply the correction sequentially so each following band is solved against the
    // already-updated composite response rather than the previous EQ state.
    for (int band = 1; band <= 5; ++band)
    {
        const auto bandID = ids[band];
        const auto frequency = parameterValue(bandID + "FREQ");
        const auto correction = getSuggestedCorrectionAtFrequency(frequency);

        // Avoid enabling a band for an imperceptibly small recommendation.
        if (std::abs(correction) < 0.35f)
            continue;

        const double frequencyHz = static_cast<double>(frequency);
        double currentCombinedDb = 0.0;
        processor.calculateEQResponse(&frequencyHz, &currentCombinedDb, 1);

        const auto targetCombinedDb = static_cast<float>(currentCombinedDb) + correction;
        const auto correctedGain = processor.calculateBandGainForResponse(
            band, frequencyHz, targetCombinedDb);

        setParameterFromControl(processor.parameters.getParameter(bandID + "GAIN"), correctedGain);
        if (parameterValue(bandID + "ON") < 0.5f)
            setParameterFromControl(processor.parameters.getParameter(bandID + "ON"), 1.0f);

        updateEQResponseCacheIfNeeded();
        ++appliedBands;
    }

    updateEQResponseCacheIfNeeded();
    presetStatus.setText(appliedBands > 0
        ? "EQ suggestion applied to " + juce::String(appliedBands) + " tone bands. Review by ear."
        : "The current suggestion is very subtle; no band needed a change.",
        juce::dontSendNotification);
    repaint(graphBounds.toNearestInt());
}

void AnalogEQAudioProcessorEditor::timerCallback()
{
    const int instrument = juce::roundToInt(parameterValue("INSTRUMENT"));
    const int stringChoice = juce::roundToInt(parameterValue("STRINGCOUNT"));
    const int tuningChoice = juce::roundToInt(parameterValue("TUNING"));

    if (instrument != lastInstrument || stringChoice != lastStringChoice
        || tuningChoice != lastTuningChoice)
        refreshTuningSelector();

    updateEQResponseCacheIfNeeded();

    if (suggestEQToggle.getToggleState() && ++suggestionUpdateCounter >= 4)
    {
        suggestionUpdateCounter = 0;
        updateSuggestedEQ();
    }
    suggestEQApplyButton.setEnabled(suggestEQToggle.getToggleState() && suggestionAvailable);

    // The live analyser occupies only the graph region; do not repaint the full chassis 20 times per second.
    if (graphBounds.isEmpty())
        repaint();
    else
        repaint(graphBounds.toNearestInt());
}
