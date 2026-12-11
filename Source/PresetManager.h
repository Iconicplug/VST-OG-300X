#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// 24 presets de fábrica (JSON embebido) + guardar/cargar XML. Índice -1 = sin preset.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    int getNumPresets() const;
    juce::String getPresetName (int index) const;
    juce::String getCurrentName() const;
    int getCurrentIndex() const;
    void loadPreset (int index);
    void step (int delta);
    void initSound();
    bool saveToFile (const juce::File&);
    bool loadFromFile (const juce::File&);

private:
    void setCurrent (int index, const juce::String& name);
    void set (const juce::String& id, float value);

    juce::AudioProcessorValueTreeState& apvts;
    juce::var factory;
};
