#include "PluginEditor.h"

namespace
{
const juce::Colour background(0xff080d0f);
const juce::Colour panel(0xff121a1d);
const juce::Colour gold(0xffffb83f);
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

    brand.setText("MIKETHEGRIND AUDIO  /  ANALOG SERIES", juce::dontSendNotification);
    brand.setColour(juce::Label::textColourId, gold);
    brand.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    addAndMakeVisible(brand);

    productName.setText("ANALOG EQ", juce::dontSendNotification);
    productName.setColour(juce::Label::textColourId, text);
    productName.setFont(juce::Font(juce::FontOptions(38.0f).withStyle("Bold")));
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

    startTimerHz(30);

    // All child components and band controls are now ready for layout.
    setSize(1280, 950);
}

AnalogEQAudioProcessorEditor::~AnalogEQAudioProcessorEditor()
{
    stopTimer();
}

void AnalogEQAudioProcessorEditor::styleKnob(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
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
    g.fillAll(background);
    auto bounds = getLocalBounds().toFloat().reduced(8.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1a2529), 0.0f, 0.0f,
                                            background, 0.0f, (float)getHeight(), false));
    g.fillRoundedRectangle(bounds, 16.0f);
    g.setColour(juce::Colour(0xff465052));
    g.drawRoundedRectangle(bounds, 16.0f, 1.0f);

    g.setColour(juce::Colour(0xff070b0d));
    g.fillRoundedRectangle(graphBounds, 8.0f);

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

    g.setColour(gold);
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
    brand.setBounds(36, 18, 600, 24);
    productName.setBounds(36, 47, 420, 52);
    tuningSetupLabel.setBounds(500, 101, 715, 15);
    instrumentSelector.setBounds(500, 118, 155, 27);
    stringCountSelector.setBounds(663, 118, 105, 27);
    tuningSelector.setBounds(776, 118, 439, 27);
    tuningInfo.setBounds(500, 147, 715, 17);

    graphLegend.setBounds(42, 158, 300, 20);
    graphBounds = { 42.0f, 180.0f, (float)getWidth() - 84.0f, 250.0f };

    const int left = 28;
    const int gap = 8;
    const int width = (getWidth() - left * 2 - gap * 6) / 7;

    for (int i = 0; i < 7; ++i)
    {
        // The editor may receive an early resize before all band controls are constructed.
        if (bands[(size_t)i] == nullptr)
            continue;

        auto& b = *bands[(size_t)i];
        const int x = left + i * (width + gap);
        b.title.setBounds(x, 455, width, 22);

        if (i == 0 || i == 6)
        {
            b.frequency.setBounds(x + (width - 100) / 2, 478, 100, 145);
            b.gain.setBounds(0, 0, 0, 0);
            b.q.setBounds(0, 0, 0, 0);
        }
        else
        {
            const int small = (width - 8) / 2;
            b.frequency.setBounds(x, 478, small, 142);
            b.gain.setBounds(x + small + 8, 478, small, 142);
            b.q.setBounds(x + (width - 100) / 2, 615, 100, 125);
        }
    }

    driveLabel.setBounds(35, 758, 125, 20);
    saturationLabel.setBounds(170, 758, 125, 20);
    outputLabel.setBounds(305, 758, 125, 20);
    driveSlider.setBounds(30, 777, 135, 120);
    saturationSlider.setBounds(165, 777, 135, 120);
    outputSlider.setBounds(300, 777, 135, 120);
    analogToggle.setBounds(455, 815, 190, 30);

    presetLabel.setBounds(680, 752, 400, 22);
    presetSelector.setBounds(680, 780, 260, 34);
    loadPresetButton.setBounds(950, 780, 120, 34);
    savePresetButton.setBounds(1080, 780, 155, 34);
    presetStatus.setBounds(680, 824, 560, 34);
    footer.setBounds(380, 915, 520, 22);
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
