// Syrup - full vocal chain (pure C++, no JUCE dependency, unit-testable)
// Tune > Gate > EQ > Comp > De-ess > Drive > Double > Chorus > Delay > Verb > Haze > Limit
#pragma once
#include "PitchCorrect.h"

namespace syrup {

constexpr double kPi = 3.14159265358979323846;
inline float dbToLin(float d) { return std::pow(10.f, d / 20.f); }
inline float linToDb(float x) { return 20.f * std::log10(std::max(x, 1e-9f)); }

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void setRaw(double nb0, double nb1, double nb2, double a0, double na1, double na2) {
        b0 = (float) (nb0 / a0); b1 = (float) (nb1 / a0); b2 = (float) (nb2 / a0); a1 = (float) (na1 / a0); a2 = (float) (na2 / a0); }
    void highpass(double fs, double f, double q = 0.7071) { double w = 2 * kPi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * q); setRaw((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void lowpass(double fs, double f, double q = 0.7071) { double w = 2 * kPi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * q); setRaw((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void peak(double fs, double f, double q, double g) { double A = std::pow(10.0, g / 40), w = 2 * kPi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * q); setRaw(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
    void lowShelf(double fs, double f, double g) {
        double A = std::pow(10.0, g / 40), w = 2 * kPi * f / fs, c = std::cos(w), s = std::sin(w), be = 2 * std::sqrt(A) * (s / 2 * std::sqrt(2.0));
        setRaw(A * ((A + 1) - (A - 1) * c + be), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - be), (A + 1) + (A - 1) * c + be, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - be); }
    void highShelf(double fs, double f, double g) {
        double A = std::pow(10.0, g / 40), w = 2 * kPi * f / fs, c = std::cos(w), s = std::sin(w), be = 2 * std::sqrt(A) * (s / 2 * std::sqrt(2.0));
        setRaw(A * ((A + 1) + (A - 1) * c + be), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - be), (A + 1) - (A - 1) * c + be, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - be); }
    float process(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

// Freeverb-style reverb
struct Verb {
    struct Comb { std::vector<float> b; int i = 0; float st = 0;
        float run(float in, float fb, float d1, float d2) { float o = b[(size_t) i]; st = o * d2 + st * d1; b[(size_t) i] = in + st * fb; if (++i >= (int) b.size()) i = 0; return o; } };
    struct AP { std::vector<float> b; int i = 0;
        float run(float in) { float bo = b[(size_t) i], o = -in + bo; b[(size_t) i] = in + bo * 0.5f; if (++i >= (int) b.size()) i = 0; return o; } };
    Comb cl[8], cr[8]; AP al[4], ar[4]; float fb = 0.84f, d1 = 0.2f, d2 = 0.8f;
    void prepare(double fs) {
        static const int ct[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, at[4] = { 556, 441, 341, 225 }; double s = fs / 44100.0;
        for (int k = 0; k < 8; ++k) { cl[k] = Comb(); cl[k].b.assign((size_t) (ct[k] * s) + 1, 0.f); cr[k] = Comb(); cr[k].b.assign((size_t) ((ct[k] + 23) * s) + 1, 0.f); }
        for (int k = 0; k < 4; ++k) { al[k] = AP(); al[k].b.assign((size_t) (at[k] * s) + 1, 0.f); ar[k] = AP(); ar[k].b.assign((size_t) ((at[k] + 23) * s) + 1, 0.f); }
    }
    void set(float room, float damp) { fb = room * 0.28f + 0.7f; d1 = damp * 0.4f; d2 = 1.f - d1; }
    void process(float inL, float inR, float& oL, float& oR) {
        float in = (inL + inR) * 0.015f, sl = 0.f, sr = 0.f;
        for (int k = 0; k < 8; ++k) { sl += cl[k].run(in, fb, d1, d2); sr += cr[k].run(in, fb, d1, d2); }
        for (int k = 0; k < 4; ++k) { sl = al[k].run(sl); sr = ar[k].run(sr); }
        oL = sl; oR = sr;
    }
};

struct ChainParams {
    bool tuneOn = true; int key = 0, scale = 0; float tuneSpeed = 10.f, tuneAmt = 100.f;
    bool gateOn = true; float gateThr = -50.f;
    bool eqOn = true; float eqLow = 0.f, eqMid = 0.f, eqAir = 2.f;
    bool compOn = true; float compAmt = 50.f;
    bool dsOn = true; float dsAmt = 4.f, dsFreq = 7000.f;
    bool drvOn = false; float drv = 6.f, drvMix = 25.f;
    bool dblOn = true; float dblMix = 35.f, dblW = 80.f;
    bool choOn = false; float choRate = 0.8f, choDep = 3.f, choMix = 30.f;
    bool dlyOn = true; float dlyMix = 18.f, dlyFb = 35.f, bpm = 140.f;
    bool verbOn = true; float verbMix = 20.f, verbSize = 40.f;
    bool hazeOn = false; float hazeMix = 30.f, hazeDark = 2200.f;
    bool limOn = true; float limGain = 3.f, limCeil = -1.f;
};

class SyrupChain {
public:
    float level = 0.f;   // output peak of last block (for UI)
    void prepare(double sr) {
        fs = sr; tune.prepare(sr); verb.prepare(sr); haze.prepare(sr);
        for (int c = 0; c < 2; ++c) { dbl[c][0].prepare((int) (0.06 * sr)); dbl[c][1].prepare((int) (0.06 * sr)); }
        dblA.prepare((int) (0.06 * sr)); dblB.prepare((int) (0.06 * sr));
        cho[0].prepare((int) (0.06 * sr)); cho[1].prepare((int) (0.06 * sr));
        dly[0].prepare((int) (1.1 * sr)); dly[1].prepare((int) (1.1 * sr)); dlyT = (float) (0.2 * sr);
        gateEnv = 0.f; gateG = 1.f; compEnv = 0.f; dsEnv = 0.f; limG = 1.f;
    }
    int latency() const { return tune.latency(); }

    void process(float* L, float* R, int n, const ChainParams& p) {
        coefficients(p);
        TuneParams tp; tp.on = p.tuneOn; tp.key = p.key; tp.scale = p.scale; tp.speedMs = p.tuneSpeed; tp.amount = p.tuneAmt / 100.f;
        const float gateThr = p.gateThr, ratio = 2.f + p.compAmt * 0.1f, compThr = -8.f - p.compAmt * 0.3f, makeup = 1.f + p.compAmt / 100.f * 1.4f;
        const float aAtk = 1.f - std::exp(-1.f / (0.005f * (float) fs)), aRel = 1.f - std::exp(-1.f / (0.12f * (float) fs));
        const float gOpen = 1.f - std::exp(-1.f / (0.01f * (float) fs)), gClose = 1.f - std::exp(-1.f / (0.15f * (float) fs)), eRel = 1.f - std::exp(-1.f / (0.05f * (float) fs));
        const float k = 1.f + p.drv * 0.5f, dm = p.drvMix / 100.f;
        const float lfoInc = (float) (1.0 / fs);
        const float dlyTgt = 30.f / std::max(40.f, p.bpm) * (float) fs, dlyFb = p.dlyFb / 100.f, dlyMix = p.dlyMix / 100.f;
        const float vMix = p.verbMix / 100.f * 1.2f, hMix = p.hazeMix / 100.f * 1.5f;
        const float ceilLin = dbToLin(p.limCeil), gin = dbToLin(p.limGain), limRel = 1.f - std::exp(-1.f / (0.06f * (float) fs));
        float peak = 0.f;
        for (int i = 0; i < n; ++i) {
            float l = L[i], r = R[i];
            tune.processStereo(l, r, tp);                                                   // always runs: constant latency
            if (p.gateOn) {                                                                  // --- Gate
                float lv = std::max(std::fabs(l), std::fabs(r)); gateEnv = lv > gateEnv ? lv : gateEnv + (lv - gateEnv) * eRel;
                bool open = linToDb(gateEnv) > gateThr; float tg = open ? 1.f : 0.03f; gateG += (tg - gateG) * (open ? gOpen : gClose); l *= gateG; r *= gateG; }
            if (p.eqOn) { l = eqA[0].process(l); l = eqL[0].process(l); l = eqM[0].process(l); l = eqH[0].process(l);   // --- EQ
                          r = eqA[1].process(r); r = eqL[1].process(r); r = eqM[1].process(r); r = eqH[1].process(r); }
            if (p.compOn) {                                                                  // --- Comp
                float lv = std::max(std::fabs(l), std::fabs(r)); compEnv += (lv - compEnv) * (lv > compEnv ? aAtk : aRel);
                float over = linToDb(compEnv) - compThr, gr = over > 0.f ? over * (1.f - 1.f / ratio) : 0.f, g = dbToLin(-gr) * makeup; l *= g; r *= g; }
            if (p.dsOn) {                                                                    // --- De-ess
                float bl = dsL.process(l), br = dsR.process(r), lv = std::max(std::fabs(bl), std::fabs(br)); dsEnv += (lv - dsEnv) * (lv > dsEnv ? 0.2f : 0.002f);
                float red = std::min(p.dsAmt, std::max(0.f, linToDb(dsEnv) + 30.f) * 0.7f), g = dbToLin(-red); l -= bl * (1.f - g); r -= br * (1.f - g); }
            if (p.drvOn) { l += std::tanh(k * l) * 0.5f * dm; r += std::tanh(k * r) * 0.5f * dm; }   // --- Drive
            if (p.dblOn) {                                                                   // --- Double
                float m = 0.5f * (l + r); dblA.push(m); dblB.push(m);
                ph[0] += 0.35f * lfoInc; ph[1] += 0.5f * lfoInc; ph[0] -= std::floor(ph[0]); ph[1] -= std::floor(ph[1]);
                float a = dblA.read((0.017f + 0.0012f * (float) std::sin(6.2831853f * ph[0])) * (float) fs), b = dblB.read((0.029f + 0.0015f * (float) std::sin(6.2831853f * ph[1])) * (float) fs);
                float w = p.dblW / 100.f, mx = p.dblMix / 100.f * 0.8f;
                l += mx * (a * (0.5f + 0.5f * w) + b * (0.5f - 0.5f * w)); r += mx * (a * (0.5f - 0.5f * w) + b * (0.5f + 0.5f * w)); }
            if (p.choOn) {                                                                   // --- Chorus
                cho[0].push(l); cho[1].push(r); ph[2] += p.choRate * lfoInc; ph[2] -= std::floor(ph[2]);
                float dep = p.choDep / 1000.f * (float) fs, base = 0.02f * (float) fs, mx = p.choMix / 100.f;
                l += mx * cho[0].read(base + dep * (float) std::sin(6.2831853f * ph[2])); r += mx * cho[1].read(base + dep * (float) std::sin(6.2831853f * (ph[2] + 0.25f))); }
            if (p.dlyOn) {                                                                   // --- Delay
                dlyT += (dlyTgt - dlyT) * 0.0005f; float dl = dly[0].read(dlyT), dr = dly[1].read(dlyT);
                dlyLp[0] += (dl - dlyLp[0]) * 0.37f; dlyLp[1] += (dr - dlyLp[1]) * 0.37f;
                dly[0].push(l + dlyLp[0] * dlyFb); dly[1].push(r + dlyLp[1] * dlyFb); l += dl * dlyMix; r += dr * dlyMix; }
            if (p.verbOn) { float vl, vr; verb.process(l, r, vl, vr); l += vl * vMix; r += vr * vMix; }   // --- Verb
            if (p.hazeOn) { float vl, vr; haze.process(l, r, vl, vr); l += hazeLp[0].process(vl) * hMix; r += hazeLp[1].process(vr) * hMix; }   // --- Haze
            if (p.limOn) {                                                                   // --- Limit
                l *= gin; r *= gin; float pk = std::max(std::fabs(l), std::fabs(r)), tg = pk > ceilLin ? ceilLin / pk : 1.f;
                limG = tg < limG ? tg : limG + (tg - limG) * limRel; l *= limG; r *= limG; }
            L[i] = l; R[i] = r; peak = std::max(peak, std::max(std::fabs(l), std::fabs(r)));
        }
        level = peak;
    }
private:
    double fs = 48000; PitchCorrector tune; Verb verb, haze;
    Biquad eqA[2], eqL[2], eqM[2], eqH[2], dsL, dsR, hazeLp[2];
    DelayLine dbl[2][2], dblA, dblB, cho[2], dly[2];
    float ph[3] = { 0, 0.3f, 0 }, dlyT = 9600.f, dlyLp[2] = { 0, 0 }, gateEnv = 0, gateG = 1, compEnv = 0, dsEnv = 0, limG = 1;
    void coefficients(const ChainParams& p) {
        for (int c = 0; c < 2; ++c) { eqA[c].highpass(fs, 80.0); eqL[c].lowShelf(fs, 200.0, p.eqLow); eqM[c].peak(fs, 3000.0, 1.0, p.eqMid); eqH[c].highShelf(fs, 10000.0, p.eqAir); hazeLp[c].lowpass(fs, p.hazeDark); }
        dsL.highpass(fs, p.dsFreq); dsR.highpass(fs, p.dsFreq);
        verb.set(p.verbSize / 100.f, 0.5f); haze.set(0.95f, 0.8f);
    }
};

} // namespace syrup
