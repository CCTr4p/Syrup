#include "../Source/SyrupChain.h"
#include <cstdio>
#include <cstdlib>
// Synthetic phrase: three vocal notes separated by silence, harmonic-rich with vibrato.
int main() {
    const double fs = 48000; const int N = (int) (fs * 4); std::vector<float> L((size_t) N), R((size_t) N), cleanL;
    double ph = 0; const double notes[3] = { 218.0, 247.0, 196.5 };
    for (int i = 0; i < N; ++i) {
        double t = i / fs; int seg = (int) (t / 1.2); double within = std::fmod(t, 1.2); float env = (seg < 3 && within < 1.0) ? (float) std::min(1.0, within * 30) : 0.f;
        double f = notes[std::min(seg, 2)] * (1.0 + 0.004 * std::sin(2 * M_PI * 5.2 * t)); ph += 2 * M_PI * f / fs;
        float x = env * 0.35f * (float) (std::sin(ph) + 0.5 * std::sin(2 * ph) + 0.3 * std::sin(3 * ph) + 0.15 * std::sin(8 * ph)) + 0.0005f * ((rand() / (float) RAND_MAX) - 0.5f);
        L[(size_t) i] = R[(size_t) i] = x;
    }
    struct Preset { const char* name; syrup::ChainParams p; } ps[3];
    ps[0].name = "defaults"; ps[1].name = "Codeine Dream (everything on)"; ps[2].name = "Drowned Lean (extreme)";
    auto& c = ps[1].p; c.drvOn = c.choOn = c.hazeOn = true; c.eqLow = 3; c.eqMid = -2; c.eqAir = -4; c.compAmt = 60; c.dblMix = 55; c.dlyMix = 30; c.dlyFb = 45; c.verbMix = 35; c.verbSize = 80; c.hazeMix = 40; c.hazeDark = 1800; c.key = 0; c.scale = 2;
    auto& e = ps[2].p; e = c; e.drv = 30; e.drvMix = 100; e.compAmt = 100; e.dlyFb = 90; e.verbMix = 100; e.verbSize = 100; e.hazeMix = 100; e.limGain = 12; e.eqLow = 12; e.eqAir = -12; e.scale = 3;
    for (auto& pr : ps) {
        syrup::SyrupChain ch; ch.prepare(fs); std::vector<float> a = L, b = R; float pk = 0, rms = 0; bool bad = false;
        for (int off = 0; off < N; off += 480) { int n = std::min(480, N - off); ch.process(&a[(size_t) off], &b[(size_t) off], n, pr.p); }
        for (int i = 0; i < N; ++i) { if (!std::isfinite(a[(size_t) i]) || !std::isfinite(b[(size_t) i])) bad = true; pk = std::max(pk, std::max(std::fabs(a[(size_t) i]), std::fabs(b[(size_t) i]))); rms += a[(size_t) i] * a[(size_t) i]; }
        printf("%-32s peak=%.3f (%.1f dBFS, ceiling %.1f)  rms=%.3f  NaN/Inf=%s\n", pr.name, pk, 20 * std::log10(pk + 1e-9), pr.p.limCeil, std::sqrt(rms / N), bad ? "YES" : "no");
    }
    // each module alone, on/off, must stay finite
    for (int m = 0; m < 12; ++m) {
        syrup::ChainParams p; p.tuneOn = p.gateOn = p.eqOn = p.compOn = p.dsOn = p.drvOn = p.dblOn = p.choOn = p.dlyOn = p.verbOn = p.hazeOn = p.limOn = false;
        bool* f[12] = { &p.tuneOn, &p.gateOn, &p.eqOn, &p.compOn, &p.dsOn, &p.drvOn, &p.dblOn, &p.choOn, &p.dlyOn, &p.verbOn, &p.hazeOn, &p.limOn }; *f[m] = true;
        syrup::SyrupChain ch; ch.prepare(fs); std::vector<float> a = L, b = R; bool bad = false;
        for (int off = 0; off < N; off += 512) { int n = std::min(512, N - off); ch.process(&a[(size_t) off], &b[(size_t) off], n, p); }
        for (float v : a) if (!std::isfinite(v) || std::fabs(v) > 8.f) bad = true;
        if (bad) printf("module %d UNSTABLE\n", m);
    }
    printf("per-module stability check done, latency=%d samples (%.1f ms)\n", syrup::SyrupChain().latency(), 1000.0 * 720 / 48000);
}
