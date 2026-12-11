#pragma once
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"

// Perilla con ajuste fino (Shift) para arrastre y rueda
struct Knob : juce::Slider
{
    void mouseDown (const juce::MouseEvent& e) override
    {
        setMouseDragSensitivity (e.mods.isShiftDown() ? 1500 : 250);
        juce::Slider::mouseDown (e);
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        auto d = w;
        if (e.mods.isShiftDown()) { d.deltaY = (w.deltaY != 0 ? w.deltaY : w.deltaX) * 0.2f; d.deltaX = 0; }
        juce::Slider::mouseWheelMove (e, d);
    }
};

// Mini-switch metálico de N posiciones (vertical u horizontal). También se puede pulsar su etiqueta.
class Switch : public juce::Component
{
public:
    Switch (juce::RangedAudioParameter&, juce::Rectangle<int> body, int positions, bool inverted = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::Rectangle<int> body;
private:
    int positions; bool inverted; int index = 0;
    juce::ParameterAttachment attachment;
};

// Todo el panel se dibuja en coordenadas del diseño original (1344x767) y se escala a 700x400
class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel (OG300XAudioProcessor&);
    ~Panel() override;
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    void addKnob (const char* id, int x, int y, int radius, juce::uint32 tint);
    void addSwitch (const char* id, juce::Rectangle<int> hit, juce::Rectangle<int> body, int positions, bool inverted = false);
    void addButton (juce::Button&, juce::Rectangle<int>);
    void chooseFile (bool saving);

    OG300XAudioProcessor& proc;
    CustomLookAndFeel lnf;
    juce::Image background;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::SliderParameterAttachment> knobAttachments;
    juce::OwnedArray<Switch> switches;
    juce::ComboBox presetBox;
    juce::TextButton prev, next, save, load, bypass, tracking, oversampling;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tooltips { this };
    float inLevel = 0, outLevel = 0, lfoPhase = 0;
    int clipHold = 0;
};

class OG300XAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit OG300XAudioProcessorEditor (OG300XAudioProcessor&);
    void resized() override {}
private:
    Panel panel;
};
