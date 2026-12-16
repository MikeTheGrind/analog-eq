#include "PluginEditor.h"

namespace
{
const juce::Colour background(0xff080d0f);
const juce::Colour panel(0xff121a1d);
const juce::Colour gold(0xffffb83f);
const juce::Colour text(0xffe6e2d9);
const juce::StringArray ids { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
const juce::StringArray names { "HIGH PASS", "LOW", "LOW MID", "MID", "HIGH MID", "HIGH", "LOW PASS" };
}

AnalogEQAudioProcessorEditor::AnalogEQAudioProcessorEditor(AnalogEQAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1280, 760);

    brand.setText("MIKETHEGRIND AUDIO  /  ANALOG SERIES", juce::dontSendNotification);
    brand.setColour(juce::Label::textColourId, gold);
    brand.setFont(juce::Font(15.0f, juce::Font::bold));
    addAndMakeVisible(brand);

    productName.setText("ANALOG EQ", juce::dontSendNotification);
    productName.setColour(juce::Label::textColourId, text);
    productName.setFont(juce::Font(juce::FontOptions(38.0f).withStyle("Bold")));
    addAndMakeVisible(productName);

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

    presetSelector.addItem("Default", 1);
    presetSelector.addItem("Warm Vocal", 2);
    presetSelector.addItem("Air & Clarity", 3);
    presetSelector.setSelectedId(1);
    presetSelector.setColour(juce::ComboBox::backgroundColourId, panel);
    presetSelector.setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(presetSelector);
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

void AnalogEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);
    auto bounds = getLocalBounds().toFloat().reduced(8.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1a2529), background,
                                            0.0f, 0.0f, 0.0f, (float)getHeight(), false));
    g.fillRoundedRectangle(bounds, 16.0f);
    g.setColour(juce::Colour(0xff465052));
    g.drawRoundedRectangle(bounds, 16.0f, 1.0f);

    auto graph = juce::Rectangle<float>(42.0f, 170.0f, (float)getWidth() - 84.0f, 270.0f);
    g.setColour(juce::Colour(0xff070b0d));
    g.fillRoundedRectangle(graph, 8.0f);
    g.setColour(juce::Colour(0xff273236));
    for (int i = 0; i <= 10; ++i)
        g.drawVerticalLine((int)(graph.getX() + graph.getWidth() * i / 10.0f), graph.getY(), graph.getBottom());
    for (int i = 0; i <= 8; ++i)
        g.drawHorizontalLine((int)(graph.getY() + graph.getHeight() * i / 8.0f), graph.getX(), graph.getRight());

    juce::Path response;
    response.startNewSubPath(graph.getX(), graph.getCentreY() + 85.0f);
    response.cubicTo(graph.getX() + graph.getWidth() * 0.10f, graph.getY() + 115.0f,
                     graph.getX() + graph.getWidth() * 0.20f, graph.getY() + 185.0f,
                     graph.getX() + graph.getWidth() * 0.32f, graph.getCentreY() + 12.0f);
    response.cubicTo(graph.getX() + graph.getWidth() * 0.46f, graph.getY() + 45.0f,
                     graph.getX() + graph.getWidth() * 0.54f, graph.getY() + 28.0f,
                     graph.getX() + graph.getWidth() * 0.68f, graph.getCentreY() + 8.0f);
    response.cubicTo(graph.getX() + graph.getWidth() * 0.82f, graph.getY() + 160.0f,
                     graph.getX() + graph.getWidth() * 0.90f, graph.getY() + 75.0f,
                     graph.getRight(), graph.getY() + 85.0f);
    g.setColour(gold);
    g.strokePath(response, juce::PathStrokeType(2.8f));

    g.setColour(juce::Colour(0xff899295));
    g.setFont(11.0f);
    g.drawText("20 Hz       50       100       200       500       1 kHz       2 kHz       5 kHz       10 kHz       20 kHz",
               graph.toNearestInt().withY((int)graph.getBottom() - 20).withHeight(18), juce::Justification::centred);
}

void AnalogEQAudioProcessorEditor::resized()
{
    brand.setBounds(36, 20, 600, 24);
    productName.setBounds(36, 52, 420, 52);

    const int left = 28;
    const int gap = 8;
    const int width = (getWidth() - left * 2 - gap * 6) / 7;
    for (int i = 0; i < 7; ++i)
    {
        auto& b = *bands[(size_t)i];
        const int x = left + i * (width + gap);
        b.title.setBounds(x, 468, width, 22);
        if (i == 0 || i == 6)
        {
            b.frequency.setBounds(x, 492, width, 150);
            b.gain.setBounds(0, 0, 0, 0);
            b.q.setBounds(0, 0, 0, 0);
        }
        else
        {
            const int small = (width - 8) / 2;
            b.frequency.setBounds(x, 492, small, 150);
            b.gain.setBounds(x + small + 8, 492, small, 150);
            b.q.setBounds(x + (width - small) / 2, 638, small, 86);
        }
    }

    analogToggle.setBounds(38, 710, 210, 28);
    presetSelector.setBounds(getWidth() - 245, 710, 205, 28);
    footer.setBounds(300, 710, 500, 28);
}
