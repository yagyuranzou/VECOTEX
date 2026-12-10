#include "PluginEditor.h"

namespace
{
const juce::Colour bg(0xff101310), panel(0xff191e1a), green(0xffb7f36b), muted(0xff89918a);
}

VECOTEXAudioProcessorEditor::BoxPanel::BoxPanel(VECOTEXAudioProcessor& p, const juce::String& t,
                                                 const juce::StringArray& ids)
    : processor(p), title(t), subtitle("SIGNAL MORPHOLOGY / " + t.toUpperCase())
{
    for (const auto& id : ids)
    {
        auto* slider = sliders.add(new juce::Slider());
        slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
        slider->setColour(juce::Slider::rotarySliderFillColourId, green);
        slider->setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff39423a));
        slider->setColour(juce::Slider::thumbColourId, green);
        slider->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider->setColour(juce::Slider::textBoxBackgroundColourId, panel);
        addAndMakeVisible(slider);
        auto* label = labels.add(new juce::Label());
        label->setText(id.fromFirstOccurrenceOf("_", false, false).replaceCharacter('_', ' ').toUpperCase(), juce::dontSendNotification);
        label->setJustificationType(juce::Justification::centred);
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(label);
        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, id, *slider));
    }
}

void VECOTEXAudioProcessorEditor::BoxPanel::paint(juce::Graphics& g)
{
    g.fillAll(panel);
    g.setColour(green);
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText(title, 28, 22, getWidth() - 56, 30, juce::Justification::centredLeft);
    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText(subtitle, 30, 53, getWidth() - 60, 18, juce::Justification::centredLeft);
}

void VECOTEXAudioProcessorEditor::BoxPanel::resized()
{
    const int count = sliders.size();
    if (count == 0) return;
    const int top = 92, bottom = 16, gap = 8;
    const int cols = juce::jmin(count, 4);
    const int rows = (count + cols - 1) / cols;
    const int cellW = (getWidth() - 48 - gap * (cols - 1)) / cols;
    const int cellH = (getHeight() - top - bottom - gap * (rows - 1)) / rows;
    for (int i = 0; i < count; ++i)
    {
        const int r = i / cols, c = i % cols;
        const int x = 24 + c * (cellW + gap), y = top + r * (cellH + gap);
        labels[i]->setBounds(x, y, cellW, 20);
        sliders[i]->setBounds(x + 2, y + 20, cellW - 4, cellH - 22);
    }
}

VECOTEXAudioProcessorEditor::VECOTEXAudioProcessorEditor(VECOTEXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      space(p, "SPACEBOX", {"space_position", "space_width", "space_depth", "space_motion", "space_density"}),
      time(p, "TIMEBOX", {"time_form", "time_mutation", "time_density", "time_movement", "time_coupling", "time_feedback", "time_chaos"}),
      force(p, "FORCEBOX", {"force_pressure", "force_tension", "force_impact", "force_resistance", "force_instability"})
{
    setSize(760, 570);
    brand.setText("VECOTƎX", juce::dontSendNotification);
    brand.setFont(juce::Font(24.0f, juce::Font::bold));
    brand.setColour(juce::Label::textColourId, green);
    addAndMakeVisible(brand);
    auto setupMaster = [](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 18);
        slider.setColour(juce::Slider::trackColourId, green);
        slider.setColour(juce::Slider::thumbColourId, green);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, panel);
    };
    setupMaster(masterMix); setupMaster(masterOutput);
    addAndMakeVisible(masterMix); addAndMakeVisible(masterOutput);
    mixLabel.setText("MIX", juce::dontSendNotification);
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    for (auto* label : { &mixLabel, &outputLabel })
    {
        label->setFont(juce::Font(9.0f, juce::Font::bold));
        label->setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(*label);
    }
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, "master_mix", masterMix);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, "master_output", masterOutput);

    footer.setText("THREE-BOX SIGNAL MORPHOLOGY SYSTEM     /     VT-001", juce::dontSendNotification);
    footer.setFont(juce::Font(10.0f));
    footer.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(footer);
    tabs.setTabBarDepth(34);
    tabs.addTab("SPACEBOX", green, &space, false);
    tabs.addTab("TIMEBOX", juce::Colour(0xff8dbaff), &time, false);
    tabs.addTab("FORCEBOX", juce::Colour(0xffffae7a), &force, false);
    addAndMakeVisible(tabs);
}

void VECOTEXAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setColour(juce::Colour(0xff2b332c));
    g.drawLine(22.0f, 58.0f, static_cast<float>(getWidth() - 22), 58.0f, 1.0f);
}

void VECOTEXAudioProcessorEditor::resized()
{
    brand.setBounds(24, 10, 250, 42);
    mixLabel.setBounds(getWidth() - 330, 8, 42, 14);
    masterMix.setBounds(getWidth() - 330, 23, 142, 28);
    outputLabel.setBounds(getWidth() - 176, 8, 54, 14);
    masterOutput.setBounds(getWidth() - 176, 23, 152, 28);
    footer.setBounds(24, getHeight() - 22, getWidth() - 48, 14);
    tabs.setBounds(22, 68, getWidth() - 44, getHeight() - 100);
}
