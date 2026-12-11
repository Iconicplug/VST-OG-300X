#include "SynthEngine.h"

namespace
{
    constexpr float kPi = juce::MathConstants<float>::pi;

    float polyBlep (float t, float dt)
    {
        if (t < dt)        { t /= dt;              return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt;  return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    // Integrador del GR-300: sierra, o trapecio al saturar el condensador (más en graves)
    float vco (float& phase, float hz, float fs, int waveform)
    {
        const float dt = juce::jlimit (0.0f, 0.45f, hz / fs);
        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;
        float y = 2.0f * phase - 1.0f;
        if (waveform == 1)
            y = juce::jlimit (-1.0f, 1.0f, y * juce::jlimit (1.4f, 3.0f, 1.4f + 220.0f / juce::jmax (hz, 40.0f) * 0.6f));
        return y - polyBlep (phase, dt);
    }
}

void SynthEngine::SVF::set (float hz, float q, float rate)
{
    g = std::tan (kPi * juce::jmin (hz, rate * 0.45f) / rate);
    k = 1.0f / q;
}

float SynthEngine::SVF::lp (float x)
{
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float v1 = a1 * (s1 + g * (x - s2));
    const float v2 = s2 + g * v1;
    s1 = 2.0f * v1 - s1;
    s2 = 2.0f * v2 - s2;
    return v2;
}

void SynthEngine::prepare (double sampleRate)
{
    fs = (float) sampleRate;
    reset();
}

void SynthEngine::reset()
{
    compEnv = env = gate = filterEnv = dcX = dcY = prevDet = peak = fuzzLp = 0;
    armed = gateOpen = false;
    // estado completo: nada puede quedar contaminado tras un reinicio
    targetHz = trackedHz = 110.0f;
    log1 = log2v = std::log2 (110.0f);
    phase1 = phase2 = lfoPhase = 0; subSign = 1;
    smoothCut = p.cutoff; smoothRes = p.resonance; smoothLevel = p.synthLevel;
    samplesSinceCross = 0; candidateHz = 0; agreeCount = 0;
    det1.reset(); det2.reset();
    for (auto& v : periods) v = 0;
    for (auto& s : stage) s = 0;
    det1.set (500.0f, 0.8f, fs); det2.set (700.0f, 0.6f, fs);
}

void SynthEngine::setParameters (const Parameters& np)
{
    p = np;
    const float sourceGain[] { 1.0f, 1.6f, 0.5f };   // Guitar, Hex, Line
    gain = juce::Decibels::decibelsToGain (p.inputGainDb) * sourceGain[juce::jlimit (0, 2, p.source)];
}

void SynthEngine::track (float x)
{
    // Filtro sidechain de fundamental
    const float hp = x - dcX + (1.0f - 2.0f * kPi * 55.0f / fs) * dcY;
    dcX = x; dcY = hp;
    const float d = det2.lp (det1.lp (hp));

    peak = juce::jmax (std::abs (d), peak * (1.0f - coef (30.0f)));
    const float hyst = peak * juce::jmap (p.trackingSens, 0.6f, 0.15f);
    const float floorLevel = juce::Decibels::decibelsToGain (juce::jmap (p.trackingSens, -34.0f, -62.0f));
    samplesSinceCross += 1.0;

    if (d < -hyst) armed = true;

    if (armed && d >= 0.0f && prevDet < 0.0f && peak > floorLevel)
    {
        armed = false;
        const double frac = d / (double) (d - prevDet);   // interpolación sub-muestra
        const double period = samplesSinceCross - frac;
        samplesSinceCross = frac;
        for (int i = 7; i > 0; --i) periods[i] = periods[i - 1];
        periods[0] = period;

        // Un ciclo puede tener 1..4 cruces (armónicos fuertes): buscar el grupo más corto que se repite
        float hz = 0;
        double last = 0, before = 0;
        for (int m = 1; m <= 4 && hz <= 0; ++m)
        {
            last = before = 0;
            for (int i = 0; i < m; ++i) { last += periods[i]; before += periods[i + m]; }
            if (before > 0 && std::abs (last / before - 1.0) < 0.04)
                hz = (float) (fs / juce::jmax (last, 1.0));
        }

        if (hz > 65.0f && hz < 1400.0f)
        {
            const bool agrees = candidateHz > 0 && std::abs (std::log2 (hz / candidateHz)) < 0.06f;
            agreeCount = agrees ? agreeCount + 1 : 0;
            candidateHz = hz;
            const float jump = std::abs (std::log2 (hz / targetHz));
            int needed = p.fastTracking ? 1 : 3;
            if (jump > 0.9f) needed += 1;                  // protección contra saltos de octava
            if (agreeCount >= needed || (gateOpen && jump < 0.06f))
            {
                targetHz = hz;
                gateOpen = true;
                const float sourceRatio[] { 1.5f, 1.35f, 1.9f };
                const float fc = juce::jlimit (110.0f, 1600.0f, hz * sourceRatio[juce::jlimit (0, 2, p.source)]);
                det1.set (fc, 0.8f, fs); det2.set (fc * 1.3f, 0.6f, fs);
            }
        }
    }
    prevDet = d;

    // Sin señal o sin cruces: cerrar la puerta y reabrir el detector
    if (peak < floorLevel || samplesSinceCross > fs / 40.0f)
    {
        gateOpen = false; agreeCount = 0; candidateHz = 0;
        if (samplesSinceCross > fs / 40.0f) for (auto& v : periods) v = 0;
        det1.set (500.0f, 0.8f, fs); det2.set (700.0f, 0.6f, fs);
    }
}

// Escalera OTA de 4 polos (tipo IR3109) con realimentación sin retardo y saturación
float SynthEngine::ladder (float x, float cutoffHz, float res)
{
    const float g = std::tan (kPi * juce::jlimit (20.0f, fs * 0.42f, cutoffHz) / fs);
    const float G = g / (1.0f + g);
    const float k = res * 4.3f;
    const float S = (G * G * G * stage[0] + G * G * stage[1] + G * stage[2] + stage[3]) / (1.0f + g);
    float u = std::tanh ((x * (1.0f + 0.5f * k) - k * S) / (1.0f + k * G * G * G * G));

    for (auto& s : stage)
    {
        const float v = (u - std::tanh (s)) * G;
        const float y = v + s;
        s = y + v;
        u = y;
    }
    return u;
}

float SynthEngine::processSample (float input)
{
    // Protección: una muestra NaN/Inf o desmesurada no debe entrar en los filtros
    const float safe = std::isfinite (input) ? juce::jlimit (-8.0f, 8.0f, input) : 0.0f;
    const float in = safe * gain;

    // Compresor suave previo al detector
    const float mag = std::abs (in);
    compEnv += (mag > compEnv ? coef (8.0f) : coef (180.0f)) * (mag - compEnv);
    const float makeup = std::pow (juce::jmax (compEnv, 0.01f) / 0.5f, -0.65f * p.compressor);
    const float x = in * juce::jmin (makeup, 8.0f);

    track (x);

    const float ax = std::abs (x);
    env += (ax > env ? coef (2.0f) : coef (p.fastTracking ? 45.0f : 120.0f)) * (ax - env);
    gate += (gateOpen ? coef (2.0f) : coef (35.0f)) * ((gateOpen ? 1.0f : 0.0f) - gate);

    // LFO
    lfoPhase += p.lfoRate / fs;
    if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
    const float lfo = p.lfoDepth * (p.lfoWave == 0 ? 4.0f * std::abs (lfoPhase - 0.5f) - 1.0f
                                                   : std::sin (2.0f * kPi * lfoPhase));
    const float vibrato = p.lfoTarget != 1 ? lfo / 12.0f : 0.0f;   // ±1 semitono
    const float wah     = p.lfoTarget != 0 ? lfo * 2.0f : 0.0f;    // ±2 octavas

    // Pitch y glide (VCO 2 con subida/bajada asimétricas)
    const float target = std::log2 (targetHz);
    log1 += coef (p.fastTracking ? 2.0f : 18.0f) * (target - log1);
    const float target2 = target + p.pitchShift / 12.0f;
    log2v += coef (juce::jmax (1.0f, target2 > log2v ? p.glideMs : p.glideMs * 1.3f)) * (target2 - log2v);
    trackedHz = std::exp2 (log1);
    const float hz1 = std::exp2 (log1 + vibrato);
    const float hz2 = std::exp2 (log2v + vibrato + p.detune / 1200.0f);

    const float oldPhase = phase1;
    float osc = vco (phase1, hz1, fs, p.waveform);
    if (phase1 < oldPhase) subSign = -subSign;                     // flip-flop de sub-octava

    // Hex Fuzz: recorte asimétrico + paso bajo
    const float drive = x * (6.0f + 40.0f * p.hexFuzz);
    const float clipped = drive > 0 ? std::tanh (drive) : juce::jmax (-0.6f, drive * 0.8f);
    fuzzLp += (1.0f - std::exp (-2.0f * kPi * 3500.0f / fs)) * (clipped - fuzzLp);
    const float fuzz = fuzzLp * juce::jmin (1.0f, env * 6.0f);

    if (p.mode == 1)      osc = 0.6f * (osc + vco (phase2, hz2, fs, p.waveform));
    else if (p.mode == 2) osc = 0.6f * (osc + subSign);
    else if (std::abs (p.detune) > 0.01f)                          // Detune también engrosa Single
        osc = 0.6f * (osc + vco (phase2, hz1 * std::exp2 (p.detune / 1200.0f), fs, p.waveform));
    if (p.mode == 3)      osc = 0.6f * osc + 0.5f * fuzz / juce::jmax (0.25f, juce::jmin (1.0f, env * 3.0f));

    // Envolvente de filtro
    filterEnv += (gateOpen ? coef (p.attackMs) : coef (250.0f)) * ((gateOpen ? juce::jmin (1.0f, env * 3.0f) : 0.0f) - filterEnv);
    const float envOct = p.envMode == 1 ? 0.0f : (p.envMode == 0 ? 1.0f : -1.0f) * filterEnv * p.envMod * 4.0f;

    smoothCut   += coef (10.0f) * (p.cutoff - smoothCut);
    smoothRes   += coef (10.0f) * (p.resonance - smoothRes);
    smoothLevel += coef (10.0f) * (p.synthLevel - smoothLevel);

    const float keyOct = p.keyTrack * std::log2 (trackedHz / 220.0f);
    const float fc = smoothCut * std::exp2 (envOct + keyOct + wah);

    // Poly: añade la guitarra completa (acordes) saturada hacia el VCF. El VCO sigue una sola nota.
    const float polyLayer = p.polyMode ? 0.5f * std::tanh (3.0f * x) : 0.0f;
    const float amp = juce::jmin (1.0f, env * 2.5f);
    const float voice = osc * amp * gate + polyLayer;

    const float filtered = ladder (voice * 0.7f, fc, smoothRes);
    const float out = smoothLevel * filtered * juce::jmin (1.0f, juce::jmax (gate, amp)) + p.hexFuzz * 0.5f * fuzz;

    if (! std::isfinite (out)) { reset(); return 0.0f; }   // vigilante: auto-recuperación
    return out;
}
