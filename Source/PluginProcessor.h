#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SynthEngine.h"
#include "PresetManager.h"

class OG300XAudioProcessor : public juce::AudioProcessor
{
public:
    OG300XAudioProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "OG-300X"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.3; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    std::atomic<float> inputPeak { 0 }, outputPeak { 0 };

private:
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void processChunk (juce::AudioBuffer<float>&, int start, int num);

    void resetAudioState();

    SynthEngine engine;
    juce::dsp::Oversampling<float> oversampler { 1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::AudioBuffer<float> mono, dry;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 512 }, synthDelay { 512 };
    juce::dsp::DelayLine<float> chorusLine { 8192 };
    double baseRate = 48000;
    int maxBlock = 512, latency = 0;
    bool osActive = true;
    float chorusPhase = 0, chorusLp[2] {}, limiterGain = 1, outGain = 1;
};
