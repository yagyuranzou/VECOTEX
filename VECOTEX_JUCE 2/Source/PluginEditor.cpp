#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
const juce::Colour bg       (0xff151815);
const juce::Colour panel    (0xff1d231f);
const juce::Colour green    (0xff80c84b);
const juce::Colour greenDim (0xff477b31);
const juce::Colour track    (0xff38413b);
const juce::Colour muted    (0xff8a9690);
const juce::Colour white    (0xfff0f2ef);
juce::Typeface::Ptr pixelTypeface;
}

juce::Font VECOTEXAudioProcessorEditor::BoxPanel::RotaryLookAndFeel::getLabelFont(juce::Label&)
{
    return pixelTypeface != nullptr ? juce::Font(pixelTypeface).withHeight(8.0f) : juce::Font(8.0f);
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
    const float start = rotaryStartAngle;
    const float end = rotaryEndAngle;
    const float angle = start + sliderPos * (end - start);

    juce::Path backgroundArc;
    backgroundArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                                start, end, true);
    g.setColour(track);
    g.strokePath(backgroundArc, juce::PathStrokeType(juce::jmax(5.0f, diameter * 0.085f),
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                           start, angle, true);
    g.setColour(green);
    g.strokePath(valueArc, juce::PathStrokeType(juce::jmax(5.0f, diameter * 0.085f),
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    const float thumbX = centreX + std::sin(angle) * arcRadius;
    const float thumbY = centreY - std::cos(angle) * arcRadius;
    const float thumbSize = juce::jmax(11.0f, diameter * 0.17f);
    g.setColour(juce::Colour(0xffa1df60));
    g.fillEllipse(thumbX - thumbSize * 0.5f, thumbY - thumbSize * 0.5f,
                  thumbSize, thumbSize);
}

VECOTEXAudioProcessorEditor::BoxPanel::BoxPanel(
    VECOTEXAudioProcessor& p, const juce::String& t, const juce::StringArray& ids)
    : processor(p), title(t)
{
    for (const auto& id : ids)
    {
        auto* slider = sliders.add(new juce::Slider());
        slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setRotaryParameters(juce::degreesToRadians(135.0f),
                                    juce::degreesToRadians(405.0f), true);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 22);
        slider->setNumDecimalPlacesToDisplay(3);
        slider->setLookAndFeel(&rotaryLookAndFeel);
        slider->setColour(juce::Slider::textBoxTextColourId, white);
        slider->setColour(juce::Slider::textBoxBackgroundColourId, bg);
        slider->setColour(juce::Slider::textBoxOutlineColourId, muted);
        addAndMakeVisible(slider);

        auto* label = labels.add(new juce::Label());
        label->setText(id.fromFirstOccurrenceOf("_", false, false).toUpperCase(),
                       juce::dontSendNotification);
        label->setJustificationType(juce::Justification::centred);
        label->setFont(pixelTypeface != nullptr ? juce::Font(pixelTypeface).withHeight(10.0f) : juce::Font(10.0f));
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(label);

        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            p.parameters, id, *slider));
    }
}

void VECOTEXAudioProcessorEditor::BoxPanel::applyPixelTypeface(juce::Typeface::Ptr typeface)
{
    for (auto* label : labels)
        label->setFont(typeface != nullptr ? juce::Font(typeface).withHeight(8.0f) : juce::Font(8.0f));
    repaint();
}

void VECOTEXAudioProcessorEditor::BoxPanel::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 32.0f);

    g.setColour(green);
    g.setFont(pixelTypeface != nullptr ? juce::Font(pixelTypeface).withHeight(17.0f) : juce::Font(17.0f));
    g.drawText(title, 20, 34, getWidth() - 40, 42, juce::Justification::centred);

    g.setColour(green);
    g.drawLine(0.0f, 88.0f, static_cast<float>(getWidth()), 88.0f, 2.6f);
}

void VECOTEXAudioProcessorEditor::BoxPanel::resized()
{
    const int count = sliders.size();
    if (count == 0)
        return;

    // One horizontal row for every BOX. TIMEBOX's seven controls define the
    // maximum shared control footprint, so the other BOXes keep the same scale.
    const int sideMargin = 74;
    const int availableWidth = getWidth() - sideMargin * 2;
    const int cellWidth = availableWidth / count;
    const int labelY = juce::jmax(150, getHeight() / 2 - 112);
    const int knobY = labelY + 22;
    const int knobHeight = 126;
    const int controlWidth = juce::jmin(132, cellWidth - 12);

    for (int i = 0; i < count; ++i)
    {
        const int centreX = sideMargin + i * cellWidth + cellWidth / 2;
        labels[i]->setBounds(centreX - cellWidth / 2, labelY, cellWidth, 20);
        sliders[i]->setBounds(centreX - controlWidth / 2, knobY,
                              controlWidth, knobHeight + 28);
    }
}

VECOTEXAudioProcessorEditor::VECOTEXAudioProcessorEditor(VECOTEXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      space(p, "SPACEBOX", {"space_position", "space_width", "space_depth", "space_motion", "space_density"}),
      time(p, "TIMEBOX", {"time_form", "time_mutation", "time_density", "time_movement", "time_coupling", "time_feedback", "time_chaos"}),
      force(p, "FORCEBOX", {"force_pressure", "force_tension", "force_impact", "force_resistance", "force_instability"})
{
    pixelTypeface = juce::Typeface::createSystemTypefaceFor(BinaryData::PressStart2P_Regular_ttf,
                                                             BinaryData::PressStart2P_Regular_ttfSize);
    space.applyPixelTypeface(pixelTypeface);
    time.applyPixelTypeface(pixelTypeface);
    force.applyPixelTypeface(pixelTypeface);
    setSize(1100, 682);
    setResizable(true, true);
    setResizeLimits(820, 520, 1600, 1000);

    if (auto svg = juce::XmlDocument::parse(BinaryData::VECOTEX_Wordmark_svg))
        brandMark = juce::Drawable::createFromSVG(*svg);
    brand.setVisible(false);

    byline.setText("by unfiltered", juce::dontSendNotification);
    byline.setFont(pixelTypeface != nullptr ? juce::Font(pixelTypeface).withHeight(8.0f) : juce::Font(8.0f));
    byline.setColour(juce::Label::textColourId, green);
    addAndMakeVisible(byline);

    auto setupBoxButton = [this](juce::TextButton& button, const juce::String& text)
    {
        button.setButtonText(text);
        button.setClickingTogglesState(false);
        button.setColour(juce::TextButton::buttonColourId, greenDim);
        button.setColour(juce::TextButton::buttonOnColourId, green);
        button.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        button.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        addAndMakeVisible(button);
    };
    setupBoxButton(spaceButton, "空間場");
    setupBoxButton(timeButton, "時間場");
    setupBoxButton(forceButton, "力場");

    spaceButton.onClick = [this] { showBox(0); };
    timeButton.onClick = [this] { showBox(1); };
    forceButton.onClick = [this] { showBox(2); };

    addAndMakeVisible(space);
    addAndMakeVisible(time);
    addAndMakeVisible(force);

    auto setupMaster = [](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 20);
        slider.setColour(juce::Slider::trackColourId, green);
        slider.setColour(juce::Slider::thumbColourId, green);
        slider.setColour(juce::Slider::textBoxTextColourId, white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, bg);
        slider.setColour(juce::Slider::textBoxOutlineColourId, muted);
    };
    setupMaster(masterMix);
    setupMaster(masterOutput);
    addAndMakeVisible(masterMix);
    addAndMakeVisible(masterOutput);

    mixLabel.setText("MIX", juce::dontSendNotification);
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    for (auto* label : { &mixLabel, &outputLabel })
    {
        label->setFont(pixelTypeface != nullptr ? juce::Font(pixelTypeface).withHeight(7.0f) : juce::Font(7.0f));
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(*label);
    }

    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "master_mix", masterMix);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "master_output", masterOutput);

    footerLeft.setText("vecotex®   unfiltered®", juce::dontSendNotification);
    footerMiddle.setText("tokyo / taipei", juce::dontSendNotification);
    footerMark.setText("未濾アンフィルタード", juce::dontSendNotification);
    for (auto* label : { &footerLeft, &footerMiddle })
    {
        label->setFont(pixelTypeface != nullptr ? juce::Font(pixelTypeface).withHeight(8.0f) : juce::Font(8.0f));
        label->setColour(juce::Label::textColourId, green);
        addAndMakeVisible(*label);
    }
    footerMark.setFont(juce::Font(13.0f, juce::Font::plain));
    footerMark.setColour(juce::Label::textColourId, green);
    addAndMakeVisible(footerMark);

    showBox(0);
}

void VECOTEXAudioProcessorEditor::styleBoxButton(juce::TextButton& button, bool selected)
{
    button.setColour(juce::TextButton::buttonColourId, selected ? green : greenDim);
    button.setColour(juce::TextButton::buttonOnColourId, green);
    button.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    button.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
}

void VECOTEXAudioProcessorEditor::showBox(int index)
{
    activeBox = juce::jlimit(0, 2, index);
    space.setVisible(activeBox == 0);
    time.setVisible(activeBox == 1);
    force.setVisible(activeBox == 2);
    styleBoxButton(spaceButton, activeBox == 0);
    styleBoxButton(timeButton, activeBox == 1);
    styleBoxButton(forceButton, activeBox == 2);
    repaint();
}

void VECOTEXAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    if (brandMark != nullptr)
        brandMark->drawWithin(g, juce::Rectangle<float>(juce::jmax(28, getWidth() / 42), 22.0f, 200.0f, 30.0f),
                              juce::RectanglePlacement::centred, 1.0f);
}

void VECOTEXAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    const int margin = juce::jmax(28, w / 42);
    const int headerHeight = juce::jmax(68, h / 7);

    brand.setBounds(margin, 22, 200, 30);
    byline.setBounds(margin + 255, 37, 120, 22);

    const int buttonWidth = juce::jlimit(92, 118, (w / 3 - 36) / 3);
    const int buttonGap = 10;
    const int buttonsWidth = buttonWidth * 3 + buttonGap * 2;
    const int buttonsX = w - margin - buttonsWidth;
    const int buttonY = 34;
    spaceButton.setBounds(buttonsX, buttonY, buttonWidth, 28);
    timeButton.setBounds(buttonsX + buttonWidth + buttonGap, buttonY, buttonWidth, 28);
    forceButton.setBounds(buttonsX + (buttonWidth + buttonGap) * 2, buttonY, buttonWidth, 28);

    const int panelX = margin - 4;
    const int panelY = headerHeight + 18;
    const int footerHeight = 72;
    const int panelH = h - panelY - footerHeight - 12;
    const auto panelBounds = juce::Rectangle<int>(panelX, panelY, w - panelX * 2, panelH);
    space.setBounds(panelBounds);
    time.setBounds(panelBounds);
    force.setBounds(panelBounds);

    const int footerY = h - 56;
    footerLeft.setBounds(margin, footerY, 190, 22);
    footerMiddle.setBounds(margin + 205, footerY, 145, 22);
    footerMark.setBounds(margin + 375, footerY, 210, 22);

    const int masterWidth = juce::jmax(150, w / 8);
    const int masterGap = 18;
    const int rightX = w - margin - masterWidth * 2 - masterGap;
    mixLabel.setBounds(rightX, h - 62, 44, 12);
    masterMix.setBounds(rightX, h - 46, masterWidth, 24);
    outputLabel.setBounds(rightX + masterWidth + masterGap, h - 62, 60, 12);
    masterOutput.setBounds(rightX + masterWidth + masterGap, h - 46, masterWidth, 24);
}
