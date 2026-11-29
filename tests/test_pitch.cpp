#include "../Source/PitchCorrect.h"
#include <cstdio>
// Synthetic "voice": harmonic-rich tone with vibrato, measured with autocorrelation-free zero-crossing on the output.
static double measure(const std::vector<float>& x, double fs, size_t from, size_t to) {
    // autocorrelation pitch estimate on the analysed span (independent of the shifter)
    int lo = (int) (fs / 1000), hi = (int) (fs / 70), n = (int) std::min<size_t>(to - from, 4096); double best = -1; int bt = lo;
    for (int t = lo; t < hi; ++t) { double s = 0; for (int j = 0; j < n - hi; ++j) s += (double) x[from + j] * x[from + j + t]; if (s > best) { best = s; bt = t; } }
    // prefer the smallest lag whose correlation is >90% of the best (avoids octave-down picks)
    for (int t = lo; t < bt; ++t) { double s = 0; for (int j = 0; j < n - hi; ++j) s += (double) x[from + j] * x[from + j + t]; if (s > 0.9 * best) { bt = t; break; } }
    double s0 = 0, sm = 0, sp = 0; for (int j = 0; j < n - hi; ++j) { s0 += (double) x[from + j] * x[from + j + bt]; sm += (double) x[from + j] * x[from + j + bt - 1]; sp += (double) x[from + j] * x[from + j + bt + 1]; }
    double den = sm - 2 * s0 + sp, tau = bt + (std::fabs(den) > 1e-12 ? 0.5 * (sm - sp) / den : 0.0);
    return fs / tau;
}
int main() {
    const double fs = 48000; const size_t N = (size_t) (fs * 3);
    struct Case { double f; int key, scale; float speed; const char* name; };
    Case cs[] = { {215, 0, 1, 0, "215Hz -> A3 (220) C major, hard"}, {236, 0, 0, 0, "236Hz -> A#3 (233.1) chromatic, hard"},
                  {200, 0, 1, 0, "200Hz -> G3 (196) C major, hard"}, {215, 0, 1, 80, "215Hz slow 80ms"} };
    for (auto& c : cs) {
        syrup::PitchCorrector pc; pc.prepare(fs); syrup::TuneParams p; p.key = c.key; p.scale = c.scale; p.speedMs = c.speed;
        std::vector<float> in(N), out(N); double ph = 0;
        for (size_t i = 0; i < N; ++i) {
            double f = c.f * (1.0 + 0.004 * std::sin(2 * M_PI * 5.0 * i / fs)); ph += 2 * M_PI * f / fs;
            in[i] = 0.4f * (float) (std::sin(ph) + 0.5 * std::sin(2 * ph) + 0.3 * std::sin(3 * ph));
            float l = in[i], r = in[i]; pc.processStereo(l, r, p); out[i] = l;
        }
        printf("%-42s in=%.1f Hz  out=%.1f Hz\n", c.name, measure(in, fs, N / 2, N - 1000), measure(out, fs, N / 2, N - 1000));
    }
    printf("latency = %d samples\n", syrup::PitchCorrector().latency());
}
