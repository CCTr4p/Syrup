// Syrup - pitch correction core (pure C++, no JUCE dependency)
// YIN pitch detection + scale snapping + dual-tap crossfaded pitch shifter.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

namespace syrup {

// ---------------------------------------------------------------- delay line
struct DelayLine {
    std::vector<float> b; int mask = 0, w = 0;
    void prepare(int maxSamples) { int n = 1; while (n < maxSamples + 8) n <<= 1; b.assign((size_t) n, 0.f); mask = n - 1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); w = 0; }
    void push(float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
    // d = 0 -> most recently pushed sample
    float read(float d) const {
        float p = (float) (w - 1) - d; int i0 = (int) std::floor(p); float f = p - (float) i0;
        return b[(size_t) (i0 & mask)] * (1.f - f) + b[(size_t) ((i0 + 1) & mask)] * f;
    }
};

// ---------------------------------------------------------------- YIN detector
class YinDetector {
public:
    float f0 = 0.f, confidence = 0.f;
    void prepare(double sampleRate) {
        decim = std::max(1, (int) std::lround(sampleRate / 12000.0));
        dfs = sampleRate / decim;
        maxTau = (int) (dfs / 70.0); minTau = std::max(2, (int) (dfs / 1000.0));
        total = win + maxTau + 2;
        ring.assign((size_t) total, 0.f); tmp.assign((size_t) total, 0.f);
        d.assign((size_t) maxTau + 2, 0.f); cm.assign((size_t) maxTau + 2, 1.f);
        wr = 0; acc = 0; accN = 0; since = 0; f0 = 0; confidence = 0;
    }
    bool push(float x) {                      // true when a new estimate is ready
        acc += x; if (++accN < decim) return false;
        ring[(size_t) wr] = acc / (float) decim; wr = (wr + 1) % total; acc = 0; accN = 0;
        if (++since < hop) return false;
        since = 0; detect(); return true;
    }
private:
    static constexpr int win = 512, hop = 64;
    int decim = 4, maxTau = 170, minTau = 12, total = 700, wr = 0, accN = 0, since = 0;
    double dfs = 12000.0; float acc = 0.f;
    std::vector<float> ring, tmp, d, cm;
    void detect() {
        for (int i = 0; i < total; ++i) tmp[(size_t) i] = ring[(size_t) ((wr + i) % total)];
        float energy = 0.f; for (int j = 0; j < win; ++j) energy += tmp[(size_t) j] * tmp[(size_t) j];
        if (energy / win < 1e-6f) { confidence = 0.f; f0 = 0.f; return; }          // silence
        for (int t = 1; t <= maxTau; ++t) {
            float s = 0.f; for (int j = 0; j < win; ++j) { float e = tmp[(size_t) j] - tmp[(size_t) (j + t)]; s += e * e; }
            d[(size_t) t] = s;
        }
        float run = 0.f; cm[0] = 1.f;
        for (int t = 1; t <= maxTau; ++t) { run += d[(size_t) t]; cm[(size_t) t] = run > 0.f ? d[(size_t) t] * (float) t / run : 1.f; }
        int best = -1;
        for (int t = minTau; t < maxTau; ++t)
            if (cm[(size_t) t] < 0.15f) { while (t + 1 < maxTau && cm[(size_t) t + 1] < cm[(size_t) t]) ++t; best = t; break; }
        if (best < 0) { float m = 1e9f; for (int t = minTau; t < maxTau; ++t) if (cm[(size_t) t] < m) { m = cm[(size_t) t]; best = t; } }
        float tau = (float) best;
        if (best > 1 && best < maxTau) {                                           // parabolic refinement
            float a = cm[(size_t) best - 1], b = cm[(size_t) best], c = cm[(size_t) best + 1], den = a - 2 * b + c;
            if (std::fabs(den) > 1e-9f) tau += 0.5f * (a - c) / den;
        }
        confidence = 1.f - cm[(size_t) best]; f0 = (float) (dfs / tau);
    }
};

// ---------------------------------------------------------------- pitch shifter
class PitchShifter {
public:
    void prepare(double fs) { W = (float) (0.030 * fs); dl.prepare((int) W + 8); phase = 0.f; }
    float latency() const { return W * 0.5f; }
    float process(float x, float ratio) {
        dl.push(x);
        phase += (1.f - ratio) / W; phase -= std::floor(phase);
        float p2 = phase + 0.5f; p2 -= std::floor(p2);
        float g1 = 0.5f - 0.5f * std::cos(6.2831853f * phase), g2 = 0.5f - 0.5f * std::cos(6.2831853f * p2);
        return dl.read(phase * W + 1.f) * g1 + dl.read(p2 * W + 1.f) * g2;
    }
private:
    DelayLine dl; float W = 1440.f, phase = 0.f;
};

// ---------------------------------------------------------------- scales
inline int scaleMask(int type) {
    static const int idx[6][12] = {
        {0,1,2,3,4,5,6,7,8,9,10,11}, {0,2,4,5,7,9,11,-1,-1,-1,-1,-1}, {0,2,3,5,7,8,10,-1,-1,-1,-1,-1},
        {0,3,5,7,10,-1,-1,-1,-1,-1,-1,-1}, {0,2,4,7,9,-1,-1,-1,-1,-1,-1,-1}, {0,2,3,5,7,8,11,-1,-1,-1,-1,-1} };
    int m = 0; for (int i = 0; i < 12; ++i) if (idx[type][i] >= 0) m |= 1 << idx[type][i]; return m;
}
inline double snapMidi(double midi, int key, int scaleType) {
    int mask = scaleMask(scaleType); double best = std::round(midi), bd = 1e9;
    for (int n = (int) std::round(midi) - 6; n <= (int) std::round(midi) + 6; ++n) {
        int rel = ((n - key) % 12 + 12) % 12;
        if ((mask >> rel) & 1) { double dd = std::fabs(n - midi); if (dd < bd) { bd = dd; best = n; } }
    }
    return best;
}

// ---------------------------------------------------------------- the corrector
struct TuneParams { bool on = true; int key = 0, scale = 0; float speedMs = 10.f, amount = 1.f; };

class PitchCorrector {
public:
    void prepare(double sr) { fs = sr; yin.prepare(sr); sl.prepare(sr); sr_.prepare(sr); ratio = target = 1.f; hold = 0; }
    int latency() const { return (int) sl.latency(); }
    float currentRatio() const { return ratio; }
    void processStereo(float& l, float& r, const TuneParams& p) {
        if (yin.push(0.5f * (l + r))) {
            if (p.on && yin.confidence > 0.85f && yin.f0 >= 70.f && yin.f0 <= 1000.f) {
                double m = 69.0 + 12.0 * std::log2((double) yin.f0 / 440.0);
                double t = snapMidi(m, p.key, p.scale);
                target = (float) std::pow(2.0, (t - m) / 12.0 * (double) p.amount); hold = 20;
            } else if (--hold <= 0) { target = 1.f; hold = 0; }
        }
        float coef = p.speedMs <= 0.5f ? 1.f : 1.f - std::exp(-1.f / (p.speedMs * 0.001f * (float) fs));
        ratio += (target - ratio) * coef;
        l = sl.process(l, ratio); r = sr_.process(r, ratio);
    }
private:
    double fs = 48000; YinDetector yin; PitchShifter sl, sr_; float ratio = 1.f, target = 1.f; int hold = 0;
};

} // namespace syrup
