#include "PluginEditor.h"

namespace
{
const juce::Colour background(0xff080b0c);
const juce::Colour panel(0xff191715);
const juce::Colour gold(0xffff9a35);
const juce::Colour text(0xffe6e2d9);
const juce::Colour muted(0xff849094);
const juce::Colour inputSpectrumColour(0xff6d98a0);
const juce::StringArray ids { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
const juce::StringArray names { "HIGH PASS", "LOW", "LOW MID", "MID", "HIGH MID", "HIGH", "LOW PASS" };
constexpr double minFrequency = 20.0;
constexpr double maxFrequency = 20000.0;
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
        b.title.setFont(juce::Font(11.0f, juce::Font::bold));
        addAndMakeVisible(b.title);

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
    const float w = (float) getWidth();
    const float h = (float) getHeight();

    // Original "EMBER FORGE" identity: forged charcoal, heat-treated steel and molten amber.
    g.fillAll(juce::Colour(0xff07090a));
    auto bounds = getLocalBounds().toFloat().reduced(7.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff29231e), 0.0f, 0.0f,
                                            juce::Colour(0xff090d0f), w, h, false));
    g.fillRoundedRectangle(bounds, 14.0f);
    g.setColour(juce::Colour(0xff8c5c32).withAlpha(0.65f));
    g.drawRoundedRectangle(bounds, 14.0f, 1.2f);

    // Restrained molten seams give the surface a recognisable signature without distracting from EQ.
    juce::Path emberSeam;
    emberSeam.startNewSubPath(8.0f, h * 0.80f);
    emberSeam.lineTo(w * 0.035f, h * 0.77f);
    emberSeam.lineTo(w * 0.055f, h * 0.82f);
    emberSeam.lineTo(w * 0.080f, h * 0.78f);
    emberSeam.lineTo(w * 0.105f, h * 0.83f);
    emberSeam.lineTo(w * 0.132f, h * 0.79f);
    g.setColour(juce::Colour(0xffff6a18).withAlpha(0.28f));
    g.strokePath(emberSeam, juce::PathStrokeType(2.2f));

    g.setColour(juce::Colour(0xffffa13c).withAlpha(0.22f));
    g.drawLine(18.0f, h * 0.17f, w - 18.0f, h * 0.17f, 1.0f);
    g.setColour(juce::Colour(0xff69472f).withAlpha(0.65f));
    g.drawLine(18.0f, h * 0.445f, w - 18.0f, h * 0.445f, 1.0f);

    // Per-band forged control bays, derived from the actual control layout.
    for (size_t i = 0; i < bands.size(); ++i)
    {
        if (bands[i] == nullptr)
            continue;

        auto card = bands[i]->title.getBounds().toFloat().expanded(5.0f, 5.0f);
        card.setBottom(juce::jmin(card.getBottom() + 255.0f * (h / 950.0f), h - 18.0f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff29231d), card.getX(), card.getY(),
                                                juce::Colour(0xff101416), card.getRight(), card.getBottom(), false));
        g.fillRoundedRectangle(card, 8.0f);
        g.setColour(juce::Colour(0xff76502f).withAlpha(0.62f));
        g.drawRoundedRectangle(card, 8.0f, 1.0f);
        g.setColour(juce::Colour(0xffff9a35).withAlpha(0.25f));
        g.drawLine(card.getX() + 9.0f, card.getY() + 26.0f,
                   card.getRight() - 9.0f, card.getY() + 26.0f, 1.0f);
        // Tiny engraved fasteners in each bay.
        g.setColour(juce::Colour(0xffa17b55).withAlpha(0.58f));
        g.fillEllipse(card.getX() + 5.0f, card.getY() + 5.0f, 3.0f, 3.0f);
        g.fillEllipse(card.getRight() - 8.0f, card.getY() + 5.0f, 3.0f, 3.0f);
    }

    // Lower processing and preset sections receive their own metal insets.
    auto analogCard = driveLabel.getBounds().getUnion(saturationLabel.getBounds())
        .getUnion(outputLabel.getBounds()).getUnion(analogToggle.getBounds())
        .toFloat().expanded(12.0f, 10.0f);
    analogCard.setBottom(analogCard.getBottom() + 118.0f * (h / 950.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff251f1a), analogCard.getX(), analogCard.getY(),
                                            juce::Colour(0xff0d1113), analogCard.getRight(), analogCard.getBottom(), false));
    g.fillRoundedRectangle(analogCard, 10.0f);
    g.setColour(juce::Colour(0xff86532c).withAlpha(0.72f));
    g.drawRoundedRectangle(analogCard, 10.0f, 1.1f);

    auto presetCard = presetLabel.getBounds().getUnion(presetSelector.getBounds())
        .getUnion(loadPresetButton.getBounds()).getUnion(savePresetButton.getBounds())
        .getUnion(presetStatus.getBounds()).toFloat().expanded(12.0f, 10.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff25201b), presetCard.getX(), presetCard.getY(),
                                            juce::Colour(0xff0d1113), presetCard.getRight(), presetCard.getBottom(), false));
    g.fillRoundedRectangle(presetCard, 10.0f);
    g.setColour(juce::Colour(0xff86532c).withAlpha(0.72f));
    g.drawRoundedRectangle(presetCard, 10.0f, 1.1f);

    // Spectrum well.
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff11191c), graphBounds.getX(), graphBounds.getY(),
                                            juce::Colour(0xff050809), graphBounds.getRight(), graphBounds.getBottom(), false));
    g.fillRoundedRectangle(graphBounds, 8.0f);
    g.setColour(juce::Colour(0xffb16b31).withAlpha(0.78f));
    g.drawRoundedRectangle(graphBounds, 8.0f, 1.1f);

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

    g.setColour(juce::Colour(0xffffa43a));
    g.strokePath(responsePath, juce::PathStrokeType(2.7f));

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
            b.frequency.setBounds(x + (width - px(100)) / 2, py(478), px(100), py(145));
            b.gain.setBounds(0, 0, 0, 0);
            b.q.setBounds(0, 0, 0, 0);
        }
        else
        {
            const int small = (width - px(8)) / 2;
            b.frequency.setBounds(x, py(478), small, py(142));
            b.gain.setBounds(x + small + px(8), py(478), small, py(142));
            b.q.setBounds(x + (width - px(100)) / 2, py(615), px(100), py(125));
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
