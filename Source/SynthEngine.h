#pragma once
#include <juce_dsp/juce_dsp.h>

// Motor monofónico: acondicionamiento, tracking por forma de onda, VCOs, VCF y LFO.
// Puede correr a fs o 4*fs. No asigna memoria.
class SynthEngine
{
public:
    struct Parameters
    {
        float inputGainDb = 0, compressor = 0.3f, trackingSens = 0.6f;
        int source = 0; bool fastTracking = true;
        int mode = 0, waveform = 0;
        float pitchShift = 0, glideMs = 15, detune = 0;
        float cutoff = 2000, resonance = 0.2f, envMod = 0.4f, attackMs = 25, keyTrack = 0.5f;
        int envMode = 0;
        float lfoRate = 4.5f, lfoDepth = 0; int lfoWave = 0, lfoTarget = 0;
        float synthLevel = 0.8f, hexFuzz = 0;
        bool polyMode = false;
    };

    void prepare (double sampleRate);   // seguro en el hilo de audio
    void reset();
    void setParameters (const Parameters&);
    float processSample (float input);

    float getTrackedHz() const { return trackedHz; }

private:
    struct SVF { float s1 = 0, s2 = 0, g = 0.1f, k = 1.0f;
                 void set (float hz, float q, float fs);
                 float lp (float x); void reset() { s1 = s2 = 0; } };

    float coef (float ms) const { return 1.0f - std::exp (-1.0f / (0.001f * ms * fs)); }
    void track (float x);
    float ladder (float x, float cutoffHz, float res);

    Parameters p;
    float fs = 48000;
    float gain = 1, compEnv = 0, env = 0, gate = 0, filterEnv = 0;
    float dcX = 0, dcY = 0;
    SVF det1, det2;
    bool armed = false, gateOpen = false;
    float prevDet = 0, peak = 0;
    double samplesSinceCross = 0;
    double periods[8] {};   // últimos intervalos entre cruces (el más reciente primero)
    float candidateHz = 0; int agreeCount = 0;
    float targetHz = 110, trackedHz = 110;
    float log1 = std::log2 (110.0f), log2v = std::log2 (110.0f);
    float phase1 = 0, phase2 = 0, subSign = 1, lfoPhase = 0;
    float fuzzLp = 0, smoothCut = 2000, smoothRes = 0.2f, smoothLevel = 0.8f;
    float stage[4] {};
};
