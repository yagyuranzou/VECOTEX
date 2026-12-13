#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
const juce::Colour bg       (0xff161716);
const juce::Colour panel    (0xff1c201d);
const juce::Colour green    (0xff7ac14e);
const juce::Colour greenDim (0xff477b31);
const juce::Colour track    (0xff38413b);
const juce::Colour muted    (0xff89928b);
const juce::Colour white    (0xfff0f2ef);
const juce::Colour control  (0xff1b1e1c);
const juce::Colour border   (0xff747e78);
const juce::Colour inactive (0xff777d78);

juce::Font pixelFont(float height)
{
    return juce::Font("Fusion Pixel monospaced", height, juce::Font::plain);
}

juce::Font pressStartFont(float height)
{
    static const auto typeface = juce::Typeface::createSystemTypefaceFor(
        BinaryData::PressStart2PRegular_ttf,
        static_cast<size_t>(BinaryData::PressStart2PRegular_ttfSize));
    return juce::Font(typeface).withHeight(height);
}
}

void VECOTEXAudioProcessorEditor::BoxPanel::RotaryLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    const float diameter = juce::jmin(static_cast<float>(width), static_cast<float>(height)) * 0.82f;
    const float radius = diameter * 0.5f;
    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float arcRadius = radius * 0.88f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float stroke = juce::jmax(5.0f, diameter * 0.085f);

    juce::Path backgroundArc;
    backgroundArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                                rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(track);
    g.strokePath(backgroundArc, juce::PathStrokeType(stroke,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(accentColour);
    g.strokePath(valueArc, juce::PathStrokeType(stroke,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float thumbX = centreX + std::sin(angle) * arcRadius;
    const float thumbY = centreY - std::cos(angle) * arcRadius;
    const float thumbSize = juce::jmax(9.0f, diameter * 0.16f);
    g.setColour(accentColour.brighter(0.18f));
    g.fillEllipse(thumbX - thumbSize * 0.5f, thumbY - thumbSize * 0.5f,
                  thumbSize, thumbSize);
}

juce::Label* VECOTEXAudioProcessorEditor::BoxPanel::RotaryLookAndFeel::createSliderTextBox(
    juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(pixelFont(8.0f));
    label->setJustificationType(juce::Justification::centred);
    label->setBorderSize(juce::BorderSize<int>(1));
    label->setColour(juce::Label::textColourId, white);
    label->setColour(juce::Label::backgroundColourId, control);
    label->setColour(juce::Label::outlineColourId, border);
    return label;
}

VECOTEXAudioProcessorEditor::BoxPanel::BoxPanel(
    VECOTEXAudioProcessor& p, const juce::String& t, const juce::StringArray& ids,
    const juce::StringArray& parameterNames, juce::Colour accent)
    : processor(p), title(t), accentColour(accent)
{
    for (const auto& id : ids)
    {
        auto* slider = sliders.add(new juce::Slider());
        slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setRotaryParameters(juce::degreesToRadians(135.0f),
                                    juce::degreesToRadians(405.0f), true);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 15);
        slider->setNumDecimalPlacesToDisplay(3);
        rotaryLookAndFeel.setAccentColour(accentColour);
        slider->setLookAndFeel(&rotaryLookAndFeel);
        slider->setColour(juce::Slider::textBoxTextColourId, white);
        slider->setColour(juce::Slider::textBoxBackgroundColourId, bg);
        slider->setColour(juce::Slider::textBoxOutlineColourId, muted);
        addAndMakeVisible(slider);

        auto* label = labels.add(new juce::Label());
        const int parameterIndex = labels.size() - 1;
        label->setText(parameterNames[parameterIndex], juce::dontSendNotification);
        label->setJustificationType(juce::Justification::centred);
        label->setFont(pixelFont(8.0f));
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(label);

        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            p.parameters, id, *slider));
    }
}

void VECOTEXAudioProcessorEditor::BoxPanel::paint(juce::Graphics& g)
{
    g.setColour(accentColour);
    g.setFont(pressStartFont(11.0f));
    g.drawText(title, 0, 116, getWidth(), 28, juce::Justification::centred, false);
}

void VECOTEXAudioProcessorEditor::BoxPanel::resized()
{
    const int count = sliders.size();
    if (count == 0)
        return;
    constexpr int left = 88;
    constexpr int availableWidth = 584;
    const int cellWidth = availableWidth / count;
    const int knobWidth = juce::jmin(64, cellWidth - 8);
    for (int i = 0; i < count; ++i)
    {
        const int centreX = left + i * cellWidth + cellWidth / 2;
        labels[i]->setBounds(centreX - cellWidth / 2, 230, cellWidth, 14);
        sliders[i]->setBounds(centreX - knobWidth / 2, 244, knobWidth, 88);
    }
}

void VECOTEXAudioProcessorEditor::MasterLookAndFeel::drawLinearSlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float left = static_cast<float>(x) + 2.0f;
    const float right = static_cast<float>(x) + static_cast<float>(width) - 2.0f;
    g.setColour(track);
    g.drawLine(left, cy, right, cy, 2.5f);
    g.setColour(green);
    g.drawLine(left, cy, juce::jlimit(left, right, sliderPos), cy, 2.5f);
    g.fillEllipse(sliderPos - 3.5f, cy - 3.5f, 7.0f, 7.0f);
}

juce::Label* VECOTEXAudioProcessorEditor::MasterLookAndFeel::createSliderTextBox(
    juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(pixelFont(6.5f));
    label->setJustificationType(juce::Justification::centred);
    label->setBorderSize(juce::BorderSize<int>(1));
    label->setColour(juce::Label::textColourId, white);
    label->setColour(juce::Label::backgroundColourId, bg);
    label->setColour(juce::Label::outlineColourId, border);
    return label;
}

VECOTEXAudioProcessorEditor::VECOTEXAudioProcessorEditor(VECOTEXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      space(p, "SPACEBOX",
            {"space_position", "space_width", "space_depth", "space_motion", "space_density"},
            {"POSITION", "WIDTH", "DEPTH", "MOTION", "DENSITY"}, juce::Colour(0xff58C9C5)),
      time(p, "TIMEBOX",
           {"time_form", "time_mutation", "time_density", "time_movement", "time_coupling", "time_feedback", "time_chaos"},
           {"FORM", "MUTATION", "DENSITY", "MOVEMENT", "COUPLING", "FEEDBACK", "CHAOS"}, juce::Colour(0xffD9A94F)),
      force(p, "FORCEBOX",
            {"force_pressure", "force_tension", "force_impact", "force_resistance", "force_instability"},
            {"PRESSURE", "TENSION", "IMPACT", "RESISTANCE", "INSTABILITY"}, juce::Colour(0xffB77BD5))
{
    const auto encodedArtwork = juce::String::fromUTF8(
        BinaryData::VECOTEX_IllustratorArtwork_txt,
        BinaryData::VECOTEX_IllustratorArtwork_txtSize);
    const auto artworkLines = juce::StringArray::fromLines(encodedArtwork);
    for (int i = 0; i < juce::jmin(3, artworkLines.size()); ++i)
    {
        juce::MemoryBlock pngData;
        juce::MemoryOutputStream pngStream(pngData, false);
        if (juce::Base64::convertFromBase64(pngStream, artworkLines[i]))
            illustratorArtwork[static_cast<size_t>(i)] =
                juce::ImageFileFormat::loadFrom(pngStream.getData(), pngStream.getDataSize());
    }

    setSize(760, 535);
    setResizable(false, false);

    auto setupBoxButton = [this](juce::TextButton& button)
    {
        button.setButtonText({});
        button.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
        button.setColour(juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
        button.setLookAndFeel(&tabLookAndFeel);
        button.setWantsKeyboardFocus(false);
        button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(button);
    };
    setupBoxButton(spaceButton);
    setupBoxButton(timeButton);
    setupBoxButton(forceButton);

    spaceButton.onClick = [this] { showBox(0); };
    timeButton.onClick = [this] { showBox(1); };
    forceButton.onClick = [this] { showBox(2); };

    addAndMakeVisible(space);
    addAndMakeVisible(time);
    addAndMakeVisible(force);

    // Keep the tab hit targets above the full-window BOX panels.
    spaceButton.toFront(false);
    timeButton.toFront(false);
    forceButton.toFront(false);

    auto setupMaster = [this](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 24, 13);
        slider.setNumDecimalPlacesToDisplay(3);
        slider.setLookAndFeel(&masterLookAndFeel);
        slider.setColour(juce::Slider::trackColourId, green);
        slider.setColour(juce::Slider::thumbColourId, green);
        slider.setColour(juce::Slider::textBoxTextColourId, white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, bg);
        slider.setColour(juce::Slider::textBoxOutlineColourId, muted);
        addAndMakeVisible(slider);
    };
    setupMaster(masterMix);
    setupMaster(masterOutput);
    masterOutput.setNumDecimalPlacesToDisplay(1);

    mixLabel.setText("MIX", juce::dontSendNotification);
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    for (auto* label : { &mixLabel, &outputLabel })
    {
        label->setFont(pixelFont(6.0f));
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(*label);
    }

    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "master_mix", masterMix);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "master_output", masterOutput);

    showBox(0);
}

void VECOTEXAudioProcessorEditor::showBox(int index)
{
    activeBox = juce::jlimit(0, 2, index);
    space.setVisible(activeBox == 0);
    time.setVisible(activeBox == 1);
    force.setVisible(activeBox == 2);
    repaint();
}

void VECOTEXAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Preserve the Illustrator page proportions: 760 x 471, centred in the
    // fixed 760 x 570 plugin window. The original wordmark and footer stay untouched.
    g.fillAll(bg);
    // Crop 35 screen pixels from the top of the original artwork and shift the complete UI upward.
    g.addTransform(juce::AffineTransform::translation(0.0f, -35.0f));
    const auto& artwork = illustratorArtwork[0];
    if (artwork.isValid())
        // Trim a small strip from the artwork's top edge and scale the remaining
    // page to the original frame, reducing the excess headroom without changing
    // the overall 760 x 471 layout.
    g.drawImage(artwork,
                0, 49, 760, 471,
                0, 102, artwork.getWidth(), artwork.getHeight() - 102,
                false);

    // Clear only the static controls baked into the Illustrator preview.
    g.setColour(panel);
    g.fillRect(275, 150, 210, 35);
    g.setColour(control);
    // No backing rectangle behind the rotary controls; keep the artwork clean.
    g.setColour(bg);
    g.fillRect(558, 480, 173, 32);

    // The three Japanese labels are part of the supplied Illustrator artwork.
    // Keep their original outlines and typography; tint only the button surfaces
    // to reflect the selected page without drawing any replacement text.
    const juce::Rectangle<float> tabBounds[] = {
        { 474.0f, 86.0f, 80.0f, 18.0f },
        { 560.0f, 86.0f, 80.0f, 18.0f },
        { 646.0f, 86.0f, 80.0f, 18.0f }
    };
    for (int i = 0; i < 3; ++i)
    {
        const bool selected = (activeBox == i);
        const auto tint = selected
            ? juce::Colour(0xffB5FF00).withAlpha(0.22f)
            : juce::Colour(0xff101510).withAlpha(0.30f);
        g.setColour(tint);
        g.fillRoundedRectangle(tabBounds[i], 5.0f);
    }
}

void VECOTEXAudioProcessorEditor::resized()
{
    space.setBounds(getLocalBounds());
    time.setBounds(getLocalBounds());
    force.setBounds(getLocalBounds());
    spaceButton.setBounds(474, 51, 80, 18);
    timeButton.setBounds(560, 51, 80, 18);
    forceButton.setBounds(646, 51, 80, 18);
    mixLabel.setBounds(568, 446, 40, 9);
    masterMix.setBounds(566, 455, 70, 15);
    outputLabel.setBounds(646, 446, 48, 9);
    masterOutput.setBounds(644, 455, 74, 15);
}
