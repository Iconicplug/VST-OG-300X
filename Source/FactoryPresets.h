#pragma once
// JSON embebido en el binario. Solo se listan los parámetros que difieren del valor inicial.
inline constexpr const char* kFactoryPresetsJson = R"JSON([
  {"name":"Metheny Lead","p":{"compressor":0.6,"waveform":1,"cutoff":1400,"resonance":0.18,"envMod":0.3,"attack":60,"lfoRate":5.2,"lfoDepth":0.12,"chorus":1,"glide":25,"fastTracking":0}},
  {"name":"Fripp Drip","p":{"compressor":0.5,"trackingSens":0.75,"envMode":2,"envMod":0.85,"attack":2,"cutoff":3200,"resonance":0.55}},
  {"name":"Summers Time","p":{"mode":1,"detune":9,"cutoff":6500,"resonance":0.15,"chorus":2,"chorusRate":1.1,"envMod":0.2}},
  {"name":"Turn the Page","p":{"mode":1,"pitchShift":7,"hexFuzz":0.3,"cutoff":1500,"resonance":0.3,"envMod":0.6,"attack":70,"glide":30}},
  {"name":"Elephant Talk","p":{"mode":1,"pitchShift":12,"glide":220,"resonance":0.97,"cutoff":700,"envMod":0.7,"lfoDepth":0.5,"lfoRate":3.2,"lfoTarget":2}},
  {"name":"Lifeson Horizon","p":{"mode":1,"detune":14,"chorus":2,"chorusRate":0.5,"dryBlend":1,"cutoff":2600,"attack":180}},
  {"name":"Holdsworth Legato","p":{"fastTracking":0,"compressor":0.8,"waveform":1,"cutoff":1100,"resonance":0.1,"envMod":0.15,"attack":220,"glide":40,"chorus":1}},
  {"name":"Arrakis Sand Lead","p":{"compressor":1,"waveform":1,"cutoff":500,"resonance":0.45,"envMod":0.8,"attack":600,"lfoDepth":0.1,"chorus":1}},
  {"name":"80s Analog Brass","p":{"mode":1,"detune":11,"cutoff":700,"resonance":0.2,"envMod":0.75,"attack":110}},
  {"name":"Cosmic VCO Solo","p":{"cutoff":2400,"resonance":0.72,"lfoDepth":0.35,"lfoRate":5.8}},
  {"name":"Sub Bass Synth","p":{"mode":2,"cutoff":240,"resonance":0.3,"envMod":0.45,"attack":5,"keyTrack":0.3,"compressor":0.6}},
  {"name":"Inverted Auto-Wah","p":{"envMode":2,"envMod":0.9,"trackingSens":0.85,"cutoff":3500,"resonance":0.68,"attack":12}},
  {"name":"Dead Space","p":{"mode":1,"pitchShift":7,"glide":450,"cutoff":550,"resonance":0.4,"attack":500,"lfoDepth":0.15,"lfoRate":0.4,"lfoTarget":1,"chorus":2}},
  {"name":"Blade Runner Pad","p":{"mode":1,"detune":18,"cutoff":800,"attack":900,"envMod":0.65,"chorus":2,"chorusRate":0.4,"fastTracking":0,"compressor":0.9}},
  {"name":"Crimson Fuzz Synth","p":{"hexFuzz":0.75,"waveform":1,"cutoff":2800,"resonance":0.3,"mode":3}},
  {"name":"Talking Guitar","p":{"resonance":0.8,"cutoff":800,"lfoDepth":0.6,"lfoRate":2.5,"lfoTarget":1,"envMod":0.4}},
  {"name":"New Wave Pulse","p":{"cutoff":1900,"resonance":0.6,"envMod":0.55,"attack":1,"keyTrack":0.9,"compressor":0.2,"chorus":1}},
  {"name":"Liquid Fusion","p":{"glide":90,"mode":1,"detune":5,"cutoff":1300,"envMod":0.35,"attack":90,"compressor":0.7,"chorus":1}},
  {"name":"Octa-Fuzz Monster","p":{"mode":2,"hexFuzz":0.9,"cutoff":1600,"resonance":0.35,"envMod":0.5,"attack":3}},
  {"name":"Glass Flute","p":{"waveform":1,"cutoff":900,"resonance":0.6,"envMod":0.2,"keyTrack":1,"attack":60,"lfoDepth":0.08}},
  {"name":"Retro Sci-Fi Sweep","p":{"attack":1500,"envMod":1,"cutoff":250,"resonance":0.7,"lfoRate":11,"lfoDepth":0.3,"lfoTarget":2}},
  {"name":"Evil Twin Harmonies","p":{"mode":1,"pitchShift":3,"detune":8,"hexFuzz":0.45,"cutoff":2700,"resonance":0.35}},
  {"name":"Clean Synth Doubler","p":{"dryBlend":1,"synthLevel":0.4,"cutoff":1800,"chorus":1}},
  {"name":"Init Analog Patch","p":{}}
])JSON";
