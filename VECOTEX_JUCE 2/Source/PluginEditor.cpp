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
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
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
        label->setFont(juce::Font(10.5f, juce::Font::plain));
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(label);

        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            p.parameters, id, *slider));
    }
}

void VECOTEXAudioProcessorEditor::BoxPanel::paint(juce::Graphics& g)
{
    // The source artwork is the converted Illustrator document. Only the
    // changing BOX heading and live controls are repainted by JUCE.
    const float sx = static_cast<float>(getWidth()) / 1100.0f;
    const float sy = static_cast<float>(getHeight()) / 682.0f;
    g.addTransform(juce::AffineTransform::scale(sx, sy));
    g.setColour(panel);
    g.fillRect(138, 139, 824, 66);
    g.setColour(accentColour);
    g.setFont(juce::Font(25.0f, juce::Font::plain));
    g.drawText(title, 138, 147, 824, 42, juce::Justification::centred);

    g.setColour(panel);
    g.fillRect(132, 302, 836, 178);
}

void VECOTEXAudioProcessorEditor::BoxPanel::resized()
{
    const int count = sliders.size();
    if (count == 0)
        return;

    // Equal-width single row: five controls for SPACE/FORCE, seven for TIME.
    const float sx = static_cast<float>(getWidth()) / 1100.0f;
    const float sy = static_cast<float>(getHeight()) / 682.0f;
    const int left = juce::roundToInt(126.0f * sx);
    const int availableWidth = juce::roundToInt(848.0f * sx);
    const int cellWidth = availableWidth / count;
    const int knobWidth = juce::jmin(juce::roundToInt(112.0f * sx), cellWidth - 6);

    for (int i = 0; i < count; ++i)
    {
        const int centreX = left + i * cellWidth + cellWidth / 2;
        labels[i]->setBounds(centreX - cellWidth / 2,
                             juce::roundToInt(310.0f * sy),
                             cellWidth, juce::roundToInt(20.0f * sy));
        sliders[i]->setBounds(centreX - knobWidth / 2,
                              juce::roundToInt(330.0f * sy),
                              knobWidth, juce::roundToInt(140.0f * sy));
    }
}

void VECOTEXAudioProcessorEditor::MasterLookAndFeel::drawLinearSlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float left = static_cast<float>(x) + 4.0f;
    const float right = static_cast<float>(x) + static_cast<float>(width) - 4.0f;
    g.setColour(track);
    g.drawLine(left, cy, right, cy, 3.5f);
    g.setColour(green);
    g.drawLine(left, cy, juce::jlimit(left, right, sliderPos), cy, 3.5f);
    g.fillEllipse(sliderPos - 4.5f, cy - 4.5f, 9.0f, 9.0f);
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

    setSize(1100, 682);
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

    auto setupMaster = [this](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 18);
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
        label->setFont(juce::Font(7.5f, juce::Font::plain));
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
    if (illustratorArtwork[static_cast<size_t>(activeBox)].isValid())
        g.drawImage(illustratorArtwork[static_cast<size_t>(activeBox)],
                    getLocalBounds().toFloat());
    else
        g.fillAll(bg);

    const float sx = static_cast<float>(getWidth()) / 1100.0f;
    const float sy = static_cast<float>(getHeight()) / 682.0f;
    g.addTransform(juce::AffineTransform::scale(sx, sy));

    // Flat, borderless BOX tabs: selected green, inactive grey.
    const juce::Rectangle<float> tabBounds[] = {
        { 686.0f, 53.0f, 118.0f, 30.0f },
        { 810.0f, 53.0f, 118.0f, 30.0f },
        { 934.0f, 53.0f, 118.0f, 30.0f }
    };
    const juce::String tabNames[] = { "SPACEBOX", "TIMEBOX", "FORCEBOX" };
    for (int i = 0; i < 3; ++i)
    {
        const bool selected = (activeBox == i);
        g.setColour(selected ? green : juce::Colour(0xff777d78));
        g.fillRect(tabBounds[i]);
        const juce::Colour tabAccents[] = {
            juce::Colour(0xff58C9C5), juce::Colour(0xffD9A94F), juce::Colour(0xffB77BD5)
        };
        g.setColour(tabAccents[i]);
        g.setFont(juce::Font(9.0f, juce::Font::bold));
        g.drawText(tabNames[i], tabBounds[i].toNearestInt(),
                   juce::Justification::centred, false);
    }

    // Clear the static master fader artwork beneath the live controls.
    g.setColour(bg);
    g.fillRect(800, 604, 300, 78);
}

void VECOTEXAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();

    space.setBounds(0, 0, w, h);
    time.setBounds(0, 0, w, h);
    force.setBounds(0, 0, w, h);

    const float sx = static_cast<float>(w) / 1100.0f;
    const float sy = static_cast<float>(h) / 682.0f;
    auto scaled = [sx, sy](int x, int y, int width, int height)
    {
        return juce::Rectangle<int>(juce::roundToInt(x * sx),
                                    juce::roundToInt(y * sy),
                                    juce::roundToInt(width * sx),
                                    juce::roundToInt(height * sy));
    };

    spaceButton.setBounds(scaled(686, 53, 118, 30));
    timeButton.setBounds(scaled(810, 53, 118, 30));
    forceButton.setBounds(scaled(934, 53, 118, 30));

    mixLabel.setBounds(scaled(816, 615, 48, 13));
    masterMix.setBounds(scaled(816, 628, 124, 25));
    outputLabel.setBounds(scaled(946, 615, 60, 13));
    masterOutput.setBounds(scaled(946, 628, 142, 25));
}
