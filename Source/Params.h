#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace syrup {
struct KnobDef { const char* key; const char* label; float mn, mx, def; const char* unit; int decimals; };
struct ModDef  { const char* id; const char* name; bool defOn; std::vector<KnobDef> knobs; };

// One table drives parameters, processor mapping and the whole editor layout.
inline const std::vector<ModDef>& modules() {
    static const std::vector<ModDef> m = {
        { "tune",  "Tune",   true,  { { "speed", "Speed",    0.f, 200.f, 10.f, " ms", 0 }, { "amt", "Amount", 0.f, 100.f, 100.f, " %", 0 } } },
        { "gate",  "Gate",   true,  { { "thr",   "Thresh", -70.f, -20.f, -50.f, " dB", 0 } } },
        { "eq",    "EQ",     true,  { { "low", "Low", -12.f, 12.f, 0.f, " dB", 1 }, { "mid", "Mid", -12.f, 12.f, 0.f, " dB", 1 }, { "air", "Air", -12.f, 12.f, 2.f, " dB", 1 } } },
        { "comp",  "Comp",   true,  { { "amt", "Amount", 0.f, 100.f, 50.f, " %", 0 } } },
        { "deess", "De-ess", true,  { { "amt", "Amount", 0.f, 12.f, 4.f, " dB", 1 }, { "freq", "Freq", 5000.f, 10000.f, 7000.f, " Hz", 0 } } },
        { "drive", "Drive",  false, { { "drv", "Drive", 0.f, 30.f, 6.f, "", 0 }, { "mix", "Mix", 0.f, 100.f, 25.f, " %", 0 } } },
        { "double","Double", true,  { { "mix", "Mix", 0.f, 100.f, 35.f, " %", 0 }, { "w", "Width", 0.f, 100.f, 80.f, " %", 0 } } },
        { "chorus","Chorus", false, { { "rate", "Rate", 0.1f, 5.f, 0.8f, " Hz", 1 }, { "dep", "Depth", 0.f, 8.f, 3.f, " ms", 1 }, { "mix", "Mix", 0.f, 100.f, 30.f, " %", 0 } } },
        { "delay", "Delay",  true,  { { "mix", "Mix", 0.f, 100.f, 18.f, " %", 0 }, { "fb", "Feedback", 0.f, 90.f, 35.f, " %", 0 }, { "bpm", "BPM", 70.f, 200.f, 140.f, "", 0 } } },
        { "verb",  "Verb",   true,  { { "mix", "Mix", 0.f, 100.f, 20.f, " %", 0 }, { "size", "Size", 0.f, 100.f, 40.f, " %", 0 } } },
        { "haze",  "Haze",   false, { { "mix", "Mix", 0.f, 100.f, 30.f, " %", 0 }, { "dark", "Dark", 500.f, 6000.f, 2200.f, " Hz", 0 } } },
        { "limit", "Limit",  true,  { { "gain", "Gain", 0.f, 12.f, 3.f, " dB", 1 }, { "ceil", "Ceiling", -6.f, 0.f, -1.f, " dB", 1 } } }
    };
    return m;
}
inline juce::StringArray keyNames()   { return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }
inline juce::StringArray scaleNames() { return { "Chromatic", "Major", "Minor", "Minor Pent.", "Major Pent.", "Harm. Minor" }; }
} // namespace syrup
