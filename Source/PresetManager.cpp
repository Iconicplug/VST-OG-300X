#include "PresetManager.h"
#include "FactoryPresets.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s)
    : apvts (s), factory (juce::JSON::parse (juce::String::fromUTF8 (kFactoryPresetsJson))) {}

int PresetManager::getNumPresets() const { return factory.size(); }

juce::String PresetManager::getPresetName (int i) const { return factory[i]["name"].toString(); }

int PresetManager::getCurrentIndex() const { return (int) apvts.state.getProperty ("presetIndex", -1); }

juce::String PresetManager::getCurrentName() const { return apvts.state.getProperty ("presetName", "").toString(); }

void PresetManager::setCurrent (int index, const juce::String& name)
{
    apvts.state.setProperty ("presetIndex", index, nullptr);
    apvts.state.setProperty ("presetName", name, nullptr);
}

void PresetManager::set (const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (value));
        param->endChangeGesture();
    }
}

void PresetManager::initSound()
{
    for (auto* base : apvts.processor.getParameters())
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (base))
            if (param->paramID != "bypass")
                param->setValueNotifyingHost (param->getDefaultValue());
    setCurrent (-1, {});
}

void PresetManager::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPresets())) return;
    initSound();
    if (auto* values = factory[index]["p"].getDynamicObject())
        for (auto& v : values->getProperties())
            set (v.name.toString(), (float) v.value);
    setCurrent (index, getPresetName (index));
}

void PresetManager::step (int delta)
{
    const int n = getNumPresets(), cur = getCurrentIndex();
    loadPreset (cur < 0 ? (delta > 0 ? 0 : n - 1) : (cur + delta + n) % n);
}

bool PresetManager::saveToFile (const juce::File& file)
{
    setCurrent (-1, file.getFileNameWithoutExtension());
    auto xml = apvts.copyState().createXml();
    return xml != nullptr && xml->writeTo (file);
}

bool PresetManager::loadFromFile (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    setCurrent (-1, file.getFileNameWithoutExtension());
    return true;
}
