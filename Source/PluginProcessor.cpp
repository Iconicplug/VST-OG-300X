#include "PluginProcessor.h"
#include "PluginEditor.h"

OG300XAudioProcessor::OG300XAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::mono(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout()),
      presets (apvts)
{
    // No se carga ningún preset: el plugin abre con el sonido inicial neutro.
}

juce::AudioProcessorValueTreeState::ParameterLayout OG300XAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using Range = juce::NormalisableRange<float>;
    auto f = [&] (const char* id, const char* name, Range r, float def)
    { l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def)); };
    auto c = [&] (const char* id, const char* name, juce::StringArray items, int def)
    { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def)); };
    auto b = [&] (const char* id, const char* name, bool def)
    { l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };

    f ("inputGain", "Input Gain", { -24, 24 }, 0);
    f ("compressor", "Compressor", { 0, 1 }, 0.3f);
    f ("trackingSens", "Tracking Sens", { 0, 1 }, 0.6f);
    c ("source", "Source", { "Guitar", "Hex", "Line" }, 0);
    b ("fastTracking", "Fast Tracking", true);
    c ("mode", "Mode", { "Single", "Duet", "Octave", "Fuzz Blend" }, 0);
    f ("pitchShift", "Pitch Shift", { -12, 12, 1 }, 0);
    f ("glide", "Rise/Fall Glide", { 1, 500, 1, 0.4f }, 15);
    f ("detune", "Detune", { -50, 50 }, 0);
    c ("waveform", "Waveform", { "Saw", "Trapezoid" }, 0);
    f ("cutoff", "Cutoff", { 20, 12000, 1, 0.35f }, 2000);
    f ("resonance", "Resonance", { 0, 1 }, 0.2f);
    f ("envMod", "Env Mod", { 0, 1 }, 0.4f);
    c ("envMode", "Env Mode", { "Normal", "Off", "Invert" }, 0);
    f ("attack", "Attack", { 1, 1500, 1, 0.4f }, 25);
    f ("keyTrack", "Key Track", { 0, 1 }, 0.5f);
    f ("lfoRate", "LFO Rate", { 0.1f, 20, 0.01f, 0.5f }, 4.5f);
    f ("lfoDepth", "LFO Depth", { 0, 1 }, 0);
    c ("lfoWave", "LFO Wave", { "Triangle", "Sine" }, 0);
    c ("lfoTarget", "LFO Target", { "VCO", "VCF", "Both" }, 0);
    f ("synthLevel", "Synth Level", { 0, 1 }, 0.8f);
    f ("hexFuzz", "Hex Fuzz", { 0, 1 }, 0);
    c ("chorus", "Chorus", { "Off", "I", "II" }, 0);
    f ("chorusRate", "Chorus Rate", { 0.1f, 5 }, 0.8f);
    b ("dryBlend", "Direct Dry Blend", false);
    f ("masterOut", "Master Out", { -24, 12 }, 0);
    b ("polyMode", "Poly Mode", false);
    b ("oversampling", "Oversampling 4x", true);
    b ("outputLimiter", "Output Limiter", true);
    b ("bypass", "Bypass", false);
    return l;
}

bool OG300XAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void OG300XAudioProcessor::prepareToPlay (double sampleRate, int block)
{
    baseRate = sampleRate;
    maxBlock = juce::jmax (1, block);
    mono.setSize (1, maxBlock);
    dry.setSize (1, maxBlock);
    oversampler.initProcessing ((size_t) maxBlock);
    latency = juce::roundToInt (oversampler.getLatencyInSamples());
    setLatencySamples (latency);   // constante, con o sin oversampling

    const juce::dsp::ProcessSpec one { sampleRate, (juce::uint32) maxBlock, 1 };
    dryDelay.prepare (one);   dryDelay.setDelay ((float) latency);
    synthDelay.prepare (one); synthDelay.setDelay ((float) latency);
    chorusLine.setMaximumDelayInSamples ((int) (sampleRate * 0.03) + 4);
    chorusLine.prepare ({ sampleRate, (juce::uint32) maxBlock, 2 });

    osActive = get ("oversampling") > 0.5f;
    engine.prepare (sampleRate * (osActive ? 4.0 : 1.0));
    resetAudioState();
}

void OG300XAudioProcessor::reset() { resetAudioState(); }

void OG300XAudioProcessor::resetAudioState()   // sin asignaciones de memoria
{
    engine.reset();
    oversampler.reset();
    dryDelay.reset(); synthDelay.reset(); chorusLine.reset();
    chorusLp[0] = chorusLp[1] = 0;
    limiterGain = 1;
    outGain = juce::Decibels::decibelsToGain (get ("masterOut"));
}

void OG300XAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int start = 0; start < buffer.getNumSamples(); start += maxBlock)
        processChunk (buffer, start, juce::jmin (maxBlock, buffer.getNumSamples() - start));
}

void OG300XAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int num)
{
    SynthEngine::Parameters p;
    p.inputGainDb = get ("inputGain");   p.compressor = get ("compressor");
    p.trackingSens = get ("trackingSens"); p.source = (int) get ("source");
    p.fastTracking = get ("fastTracking") > 0.5f;
    p.mode = (int) get ("mode");         p.waveform = (int) get ("waveform");
    p.pitchShift = get ("pitchShift");   p.glideMs = get ("glide");      p.detune = get ("detune");
    p.cutoff = get ("cutoff");           p.resonance = get ("resonance"); p.envMod = get ("envMod");
    p.attackMs = get ("attack");         p.keyTrack = get ("keyTrack");  p.envMode = (int) get ("envMode");
    p.lfoRate = get ("lfoRate");         p.lfoDepth = get ("lfoDepth");
    p.lfoWave = (int) get ("lfoWave");   p.lfoTarget = (int) get ("lfoTarget");
    p.synthLevel = get ("synthLevel");   p.hexFuzz = get ("hexFuzz");
    p.polyMode = get ("polyMode") > 0.5f;

    const bool useOS = get ("oversampling") > 0.5f;
    if (useOS != osActive)
    {
        osActive = useOS;
        oversampler.reset();
        engine.prepare (baseRate * (useOS ? 4.0 : 1.0));
    }
    engine.setParameters (p);

    float* m = mono.getWritePointer (0);
    const float* source = buffer.getReadPointer (0, start);
    for (int i = 0; i < num; ++i)   // entrada saneada antes de cualquier filtro o retardo
        m[i] = std::isfinite (source[i]) ? juce::jlimit (-8.0f, 8.0f, source[i]) : 0.0f;
    float* d = dry.getWritePointer (0);
    const float inGain = juce::Decibels::decibelsToGain (p.inputGainDb);
    float inPk = 0, outPk = 0;

    for (int i = 0; i < num; ++i)
    {
        inPk = juce::jmax (inPk, std::abs (m[i] * inGain));
        dryDelay.pushSample (0, m[i]);
        d[i] = dryDelay.popSample (0);
    }

    if (useOS)
    {
        auto block = juce::dsp::AudioBlock<float> (mono).getSubBlock (0, (size_t) num);
        auto up = oversampler.processSamplesUp (block);
        float* u = up.getChannelPointer (0);
        for (size_t i = 0; i < up.getNumSamples(); ++i) u[i] = engine.processSample (u[i]);
        oversampler.processSamplesDown (block);
    }
    else
    {
        for (int i = 0; i < num; ++i)
        {
            synthDelay.pushSample (0, engine.processSample (m[i]));
            m[i] = synthDelay.popSample (0);
        }
    }

    const int chorus = (int) get ("chorus");
    const float rate = get ("chorusRate") * (chorus == 2 ? 1.6f : 1.0f);
    const float depthMs = chorus == 2 ? 2.6f : 1.5f;
    const bool dryOn = get ("dryBlend") > 0.5f, limit = get ("outputLimiter") > 0.5f, bypass = get ("bypass") > 0.5f;
    const float targetGain = juce::Decibels::decibelsToGain (get ("masterOut"));
    const float sr = (float) baseRate;
    const float lpCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 8000.0f / sr);
    const float release = 1.0f - std::exp (-1.0f / (0.08f * sr));
    const int channels = juce::jmin (2, getTotalNumOutputChannels(), buffer.getNumChannels());

    for (int i = 0; i < num; ++i)
    {
        outGain += 0.002f * (targetGain - outGain);
        const float s = m[i] + (dryOn ? d[i] * inGain : 0.0f);
        float out[2] { s, s };

        // Chorus BBD estéreo (LFO en contrafase)
        chorusPhase += rate / sr;
        if (chorusPhase >= 1.0f) chorusPhase -= 1.0f;
        const float tri = 4.0f * std::abs (chorusPhase - 0.5f) - 1.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            chorusLine.pushSample (ch, s);
            const float wet = chorusLine.popSample (ch, (6.0f + depthMs * (ch == 0 ? tri : -tri)) * 0.001f * sr);
            chorusLp[ch] += lpCoef * (wet - chorusLp[ch]);
            if (chorus != 0) out[ch] = 0.7f * (s + chorusLp[ch]);
            out[ch] *= outGain;
        }

        if (limit)   // ataque instantáneo, techo -0.3 dBFS
        {
            const float pk = juce::jmax (std::abs (out[0]), std::abs (out[1]));
            const float needed = pk > 0.966f ? 0.966f / pk : 1.0f;
            limiterGain = needed < limiterGain ? needed : limiterGain + release * (needed - limiterGain);
            out[0] *= limiterGain; out[1] *= limiterGain;
        }

        if (bypass) out[0] = out[1] = d[i];
        if (channels == 1) out[0] = 0.5f * (out[0] + out[1]);

        if (! std::isfinite (out[0]) || ! std::isfinite (out[1]))   // última red de seguridad
        {
            resetAudioState();
            out[0] = out[1] = 0.0f;
        }

        for (int ch = 0; ch < channels; ++ch)
        {
            buffer.setSample (ch, start + i, out[ch]);
            outPk = juce::jmax (outPk, std::abs (out[ch]));
        }
    }

    inputPeak.store (juce::jmax (inputPeak.load(), inPk));
    outputPeak.store (juce::jmax (outputPeak.load(), outPk));
}

juce::AudioProcessorEditor* OG300XAudioProcessor::createEditor() { return new OG300XAudioProcessorEditor (*this); }

void OG300XAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void OG300XAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OG300XAudioProcessor(); }
