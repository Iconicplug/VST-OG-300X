// Prueba: tracking en varias notas, 24 presets sin NaN/saturación y captura de la interfaz.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>


// Devuelve el pico de salida de un tono tras 'blocks' bloques de 256 muestras
static float tone (OG300XAudioProcessor& proc, float hz, float amp, int blocks, long& t)
{
    juce::MidiBuffer midi;
    float peak = 0;
    for (int b = 0; b < blocks; ++b)
    {
        juce::AudioBuffer<float> buf (2, 256);
        for (int i = 0; i < 256; ++i, ++t)
            buf.setSample (0, i, amp * std::sin (6.2831853f * hz * (float) t / 48000.0f));
        proc.processBlock (buf, midi);
        if (b >= blocks / 2)
            for (int i = 0; i < 256; ++i)
                peak = juce::jmax (peak, std::isfinite (buf.getSample (0, i)) ? std::abs (buf.getSample (0, i)) : 0.0f);
    }
    return peak;
}

static int silenceTests()
{
    int failures = 0;
    juce::MidiBuffer midi;
    for (float bad : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), 1.0e30f })
        for (float os : { 1.0f, 0.0f })
        {
            OG300XAudioProcessor proc;
            proc.apvts.getParameter ("oversampling")->setValueNotifyingHost (os);
            proc.prepareToPlay (48000, 256);
            long t = 0;
            tone (proc, 196, 0.3f, 100, t);
            juce::AudioBuffer<float> glitch (2, 256);
            glitch.clear(); glitch.setSample (0, 10, bad);
            proc.processBlock (glitch, midi);
            const float after = tone (proc, 196, 0.3f, 400, t);
            std::cout << "tras muestra corrupta " << bad << " (OS " << os << "): pico " << after << "\n";
            failures += after < 0.05f;
        }

    // saltos bruscos entre cuerdas, sin pausa, en ambos modos de tracking
    for (float fast : { 1.0f, 0.0f })
    {
        OG300XAudioProcessor proc;
        proc.apvts.getParameter ("fastTracking")->setValueNotifyingHost (fast);
        proc.prepareToPlay (48000, 256);
        long t = 0;
        float quietest = 10;
        juce::Random rng (7);
        for (int n = 0; n < 300; ++n)
            quietest = juce::jmin (quietest, tone (proc, 82.41f * std::pow (2.0f, (float) rng.nextInt (46) / 12.0f), 0.2f, 40, t));
        std::cout << "300 saltos de nota (fast " << fast << "): pico minimo " << quietest << "\n";
        failures += quietest < 0.05f;
    }
    // cuerdas "sucias": armonicos fuertes aleatorios + ruido; el detector no debe quedarse mudo
    juce::Random rng (11);
    int mute = 0;
    for (int n = 0; n < 200; ++n)
    {
        SynthEngine e; e.prepare (192000); e.setParameters ({});
        const float hz = 82.41f * std::pow (2.0f, (float) rng.nextInt (40) / 12.0f);
        const float a2 = rng.nextFloat() * 1.5f, a3 = rng.nextFloat(), ph = rng.nextFloat() * 6.28f;
        float peak = 0;
        for (int i = 0; i < 96000; ++i)
        {
            const float w = 6.2831853f * hz * (float) i / 192000.0f;
            const float y = e.processSample (0.15f * (std::sin (w) + a2 * std::sin (2 * w + ph) + a3 * std::sin (3 * w))
                                             + 0.01f * (rng.nextFloat() - 0.5f));
            if (i > 48000) peak = juce::jmax (peak, std::abs (y));
        }
        mute += peak < 0.05f;
    }
    std::cout << "cuerdas con armonicos mudas: " << mute << " de 200\n";
    return failures + mute;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int failures = silenceTests();

    for (float hz : { 82.41f, 110.0f, 196.0f, 329.63f, 659.25f, 987.77f })
    {
        SynthEngine e; e.prepare (192000); e.setParameters ({});
        for (int i = 0; i < 96000; ++i)
        {
            const float w = juce::MathConstants<float>::twoPi * hz * (float) i / 192000.0f;
            e.processSample (0.25f * std::sin (w) + 0.15f * std::sin (2 * w) + 0.08f * std::sin (3 * w));
        }
        const float cents = 1200.0f * std::log2 (e.getTrackedHz() / hz);
        std::cout << "nota " << hz << " Hz -> " << e.getTrackedHz() << " Hz\n";
        failures += std::abs (cents) > 10.0f;
    }

    OG300XAudioProcessor proc;
    failures += proc.presets.getCurrentIndex() != -1 || proc.presets.getNumPresets() != 24;
    proc.prepareToPlay (48000, 256);
    juce::MidiBuffer midi;
    float worst = 0, quietest = 10;
    for (int n = 0; n < 24; ++n)
    {
        proc.presets.loadPreset (n);
        float peak = 0;
        for (int b = 0; b < 200; ++b)
        {
            juce::AudioBuffer<float> buf (2, b % 7 == 0 ? 600 : 256);   // incluye bloques mayores
            for (int i = 0; i < buf.getNumSamples(); ++i)
                buf.setSample (0, i, 0.3f * std::sin (6.2831853f * 196.0f * (float) (b * 256 + i) / 48000.0f));
            proc.processBlock (buf, midi);
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float v = buf.getSample (0, i);
                if (! std::isfinite (v)) ++failures;
                peak = juce::jmax (peak, std::abs (v));
            }
        }
        worst = juce::jmax (worst, peak); quietest = juce::jmin (quietest, peak);
    }
    std::cout << "presets: pico min " << quietest << " max " << worst << "\n";
    failures += worst > 1.0f || quietest < 0.01f;

    proc.presets.initSound();
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    const auto shot = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile ("preview.png");
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat().writeImageToStream (shot, stream);

    std::cout << (failures == 0 ? "OK" : "FALLOS: " + juce::String (failures).toStdString()) << "\n";
    return failures;
}
