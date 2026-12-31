// Prisma: brillo en paralelo. salida = original + foco·PA1(original) + aire·PA2(original).
// Los pasaaltos son de primer orden, así la suma siempre da un estante suave, sin cancelaciones.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace prisma {
constexpr double kTau = 6.283185307179586;
constexpr double kCut[2][3] = { { 900, 2400, 4800 }, { 8000, 13000, 21000 } }; // foco, aire
constexpr double kMax[2] = { 10, 14 };                                          // dB con la perilla al máximo
constexpr double kLook = .004;                                                  // segundos que se adelanta el cuidado de las eses

inline double lin(double d) { return std::pow(10., d / 20); }
inline double amount(int k, double v) { return lin(kMax[k] * v / 100) - 1; } // 0..100 -> cuánta señal filtrada se suma

// Pasaaltos de un polo ajustado para que la magnitud coincida con el analógico en `m`.
struct Hp {
    double b = 1, p = 0;
    static Hp make(double fc, double sr) {
        const double p = std::exp(-kTau * fc / sr), m = std::min(fc * 1.2, sr * .3), w = kTau * m / sr, d = std::hypot(1 - p * std::cos(w), p * std::sin(w));
        return { (m / std::hypot(m, fc)) * d / (2 * std::sin(w / 2)), p };
    }
};
struct HpState { double x = 0, y = 0; double run(const Hp& h, double v) { y = h.b * (v - x) + h.p * y; x = v; return y; } };
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    static Biquad highpass(double f, double q, double sr) { const double w = kTau * f / sr, c = std::cos(w), s = std::sin(w) / 2 / q, a0 = 1 + s; Biquad r; r.b0 = r.b2 = (1 + c) / 2 / a0; r.b1 = -(1 + c) / a0; r.a1 = -2 * c / a0; r.a2 = (1 - s) / a0; return r; }
};
struct BiquadState { double p = 0, r = 0; double run(const Biquad& q, double v) { const double o = q.b0 * v + p; p = q.b1 * v - q.a1 * o + r; r = q.b2 * v - q.a2 * o; return o; } };

struct Params { float amount[2] { 45, 40 }; int cut[2] { 1, 0 }; float guard = 80; bool match = true, original = false; };

// Respuesta de la suma, en dB, sin el cuidado de las eses.
inline double response(double f, double sr, const Params& p) {
    double re = 1, im = 0; const double w = kTau * f / sr;
    for (int k = 0; k < 2; ++k) {
        const Hp h = Hp::make(kCut[k][p.cut[k]], sr); const double g = amount(k, p.amount[k]);
        const double nr = h.b * (1 - std::cos(w)), ni = h.b * std::sin(w), dr = 1 - h.p * std::cos(w), di = h.p * std::sin(w), m = dr * dr + di * di;
        re += g * (nr * dr + ni * di) / m; im += g * (ni * dr - nr * di) / m;
    }
    return 20 * std::log10(std::hypot(re, im) + 1e-9);
}

// Mide cuánto de cada componente se percibe (realce de agudos tipo K) y de ahí saca la ganancia que
// iguala el volumen para cualquier posición de las perillas, sin esperar a escuchar de nuevo.
// Componentes: original, foco, aire, foco dentro de las eses, aire dentro de las eses.
class Match {
public:
    static constexpr int kN = 5, kPairs = 15;
    using Cov = std::array<double, kPairs>;
    Match() { cov = sum = prior(); }
    // Valores de una voz típica con cada par de tallas (la de la demo): sirven hasta que suena algo.
    static const Cov& prior(int foco = 1, int aire = 0) {
        static const Cov t[9] = {
            { { 1, 0.268, 0.00712, 0.00322, 0.0007, 0.268, 0.0333, 0.00319, 0.000942, 0.00656, 0.000943, 0.000642, 0.00142, 0.000684, 0.000559 } },
            { { 1, 0.268, 0.00361, 0.00322, 0.00058, 0.268, 0.0209, 0.00319, 0.000741, 0.003, 0.000742, 0.000481, 0.00142, 0.000569, 0.00043 } },
            { { 1, 0.268, 0.00209, 0.00322, 0.000443, 0.268, 0.0133, 0.00319, 0.000548, 0.00141, 0.000549, 0.000297, 0.00142, 0.000433, 0.000268 } },
            { { 1, 0.057, 0.00712, 0.00123, 0.0007, 0.0565, 0.0182, 0.00121, 0.000798, 0.00656, 0.000798, 0.000642, 0.000813, 0.00064, 0.000559 } },
            { { 1, 0.057, 0.00361, 0.00123, 0.00058, 0.0565, 0.0116, 0.00121, 0.000655, 0.003, 0.000655, 0.000481, 0.000813, 0.000544, 0.00043 } },
            { { 1, 0.057, 0.00209, 0.00123, 0.000443, 0.0565, 0.00755, 0.00121, 0.000496, 0.00141, 0.000496, 0.000297, 0.000813, 0.000418, 0.000268 } },
            { { 1, 0.0169, 0.00712, 0.000844, 0.0007, 0.0163, 0.0102, 0.000813, 0.000713, 0.00656, 0.000713, 0.000642, 0.000663, 0.000605, 0.000559 } },
            { { 1, 0.0169, 0.00361, 0.000844, 0.00058, 0.0163, 0.0067, 0.000813, 0.000602, 0.003, 0.000602, 0.000481, 0.000663, 0.000522, 0.00043 } },
            { { 1, 0.0169, 0.00209, 0.000844, 0.000443, 0.0163, 0.00443, 0.000813, 0.000463, 0.00141, 0.000463, 0.000297, 0.000663, 0.000405, 0.000268 } },
        };
        return t[foco * 3 + aire];
    }
    void prepare(double sr) { hp = Biquad::highpass(60, .5, sr); sh = Hp::make(1700, sr); hop = std::max(1, (int) std::lround(sr * .1)); clear(); }
    void clear() { for (auto& c : st) c.fill({}); acc.fill(0); n = 0; }
    void restart(int foco, int aire) { cov = sum = prior(foco, aire); seen = 4; } // otra talla: vuelve a aprender rápido
    void push(int ch, const double* v) { double k[kN]; for (int i = 0; i < kN; ++i) { auto& s = st[(size_t) ch][(size_t) i]; const double a = s.q.run(hp, v[i]); k[i] = a + .58 * s.h.run(sh, a); } int j = 0; for (int a = 0; a < kN; ++a) for (int b = a; b < kN; ++b) acc[(size_t) j++] += k[a] * k[b]; }
    void step() {
        if (++n < hop) return;
        const double e = acc[0] / n; top = std::max(e, top * .9985); // solo los tramos que suenan
        if (e > top * .01 && e > 1e-8) { seen = std::min(seen + 1, 150.); const double w = 1 / seen; for (size_t i = 0; i < kPairs; ++i) sum[i] += (acc[i] / n - sum[i]) * w; if (sum[0] > 0) for (size_t i = 0; i < kPairs; ++i) cov[i] = sum[i] / sum[0]; }
        acc.fill(0); n = 0;
    }
    double gain(double gf, double ga, double guard) const {
        const double c[kN] = { 1, gf, ga, -guard * gf, -guard * ga }; double e = 0; int j = 0;
        for (int a = 0; a < kN; ++a) for (int b = a; b < kN; ++b) e += cov[(size_t) j++] * c[a] * c[b] * (a == b ? 1 : 2);
        return std::sqrt(1 / std::clamp(e, .1, 100.));
    }
    const Cov& learned() const { return cov; }
    void load(const Cov& c) { if (!(c[0] > .5 && c[0] < 2)) return; for (double v : c) if (!std::isfinite(v) || std::abs(v) > 100) return; cov = c; sum = c; seen = 20; }
private:
    struct S { BiquadState q; HpState h; };
    std::array<std::array<S, kN>, 2> st {}; Biquad hp; Hp sh; Cov acc {}, sum {}, cov; int hop = 4800, n = 0; double top = 0, seen = 4; // arranca apoyado en la voz típica y se va acomodando
};

class Engine {
public:
    void prepare(double rate) {
        sr = rate; look = (int) std::lround(kLook * sr);
        for (int k = 0; k < 2; ++k) for (int i = 0; i < 3; ++i) hp[k][i] = Hp::make(kCut[k][i], sr);
        es = Biquad::highpass(4300, .7, sr); kPow = 1 - std::exp(-1 / (.004 * sr)); up = 1 - std::exp(-1 / (.0015 * sr)); dn = 1 - std::exp(-1 / (.03 * sr)); topDecay = std::exp(-1 / (25. * sr));
        smooth = 1 - std::exp(-1 / (.012 * sr)); every = std::max(1, (int) (sr / 8000)); mt.prepare(sr); bin = std::max(1, (int) std::lround(sr * .01));
        for (auto& d : delay) d.assign((size_t) look + 1, 0.f);
        reset();
    }
    void reset() {
        for (auto& d : delay) std::fill(d.begin(), d.end(), 0.f);
        for (auto& c : fs) for (auto& k : c) k.fill({});
        e1 = e2 = {}; pa = pb = ess = target = 0; top = 0; pos = 0; tick = 0; mt.clear(); first = true;
    }
    void set(const Params& q) { if (q.cut[0] != p.cut[0] || q.cut[1] != p.cut[1]) mt.restart(q.cut[0], q.cut[1]); p = q; }
    int latency() const { return look; }

    void process(float* L, float* R, int n) {
        const int chs = R ? 2 : 1; float* io[2] = { L, R };
        const double g[2] = { p.original ? 0 : amount(0, p.amount[0]), p.original ? 0 : amount(1, p.amount[1]) }, G = p.guard / 100., half = 1. / chs;
        const bool flat = g[0] == 0 && g[1] == 0;
        const auto goal = [&] { return p.match && !p.original ? mt.gain(g[0], g[1], G) : 1.; };
        if (first) { first = false; for (int k = 0; k < 2; ++k) { amt[k] = g[k]; for (int i = 0; i < 3; ++i) mix[k][i] = p.cut[k] == i; } guard = G; out = to = goal(); turn = 0; }
        const double outK = p.match && !p.original && !flat ? smooth * .5 : smooth;
        for (int i = 0; i < n; ++i) {
            double m = 0; for (int c = 0; c < chs; ++c) { if (!std::isfinite(io[c][i])) io[c][i] = 0; m += io[c][i] * half; }
            // Probabilidad de "ese": los agudos dominan sobre el resto.
            const double hi = e2.run(es, e1.run(es, m)); pa += kPow * (m * m - pa); pb += kPow * (hi * hi - pb); top = std::max(std::abs(m), top * topDecay);
            if (--tick <= 0) { tick = every; const double gate = std::max(top * .018, 1e-4); target = pa < gate * gate ? 0 : std::clamp((10 * std::log10((pb + 1e-12) / (pa + 1e-12)) + 8) / 4, 0., 1.); }
            ess += (target - ess) * (target > ess ? up : dn);
            for (int k = 0; k < 2; ++k) { amt[k] = glide(amt[k], g[k], smooth); for (int j = 0; j < 3; ++j) mix[k][j] = glide(mix[k][j], p.cut[k] == j ? 1. : 0., smooth); }
            guard = glide(guard, G, smooth); out = glide(out, to, outK);
            const double d = 1 - guard * ess;
            for (int c = 0; c < chs; ++c) {
                auto& line = delay[(size_t) c]; const double x = line[(size_t) pos]; line[(size_t) pos] = io[c][i]; // la señal sale `look` muestras después
                double v[5] = { x, 0, 0, 0, 0 };
                for (int k = 0; k < 2; ++k) for (int j = 0; j < 3; ++j) v[1 + k] += mix[k][j] * fs[(size_t) c][(size_t) k][(size_t) j].run(hp[k][j], x);
                v[3] = v[1] * ess; v[4] = v[2] * ess; mt.push(c, v);
                const double y = (x + d * (amt[0] * v[1] + amt[1] * v[2])) * out;
                io[c][i] = (float) y; peak = std::max(peak, (float) std::abs(x));
            }
            mt.step(); if (++pos >= look) pos = 0;
            peakEss = std::max(peakEss, (float) ess);
            if (++binAt >= bin) { const auto w = written.load(std::memory_order_relaxed); peaks[w % kBins].store(peak, std::memory_order_relaxed); esses[w % kBins].store(peakEss, std::memory_order_relaxed); written.store(w + 1, std::memory_order_release); peak = peakEss = 0; binAt = 0; }
            if (++turn >= 64) { turn = 0; to = goal(); }
        }
    }
    Match& matching() { return mt; }
    double matchGain() const { return mt.gain(amount(0, p.amount[0]), amount(1, p.amount[1]), p.guard / 100.); }

    // Lo que lee la pantalla: pico y ese cada 10 ms, ya alineados con lo que sale.
    static constexpr uint32_t kBins = 1024;
    std::array<std::atomic<float>, kBins> peaks {}, esses {}; std::atomic<uint32_t> written { 0 };
private:
    static double glide(double v, double to, double k) { v += (to - v) * k; return std::abs(to - v) < 1e-7 ? to : v; }
    double sr = 48000, kPow = 0, up = 0, dn = 0, topDecay = 1, smooth = 1; int look = 192, every = 6;
    Params p; Hp hp[2][3]; Biquad es; BiquadState e1, e2; Match mt;
    std::array<std::vector<float>, 2> delay; std::array<std::array<std::array<HpState, 3>, 2>, 2> fs {};
    double pa = 0, pb = 0, ess = 0, target = 0, top = 0, amt[2] {}, mix[2][3] {}, guard = 0, out = 1, to = 1; int turn = 0, pos = 0, tick = 0; bool first = true;
    float peak = 0, peakEss = 0; int bin = 480, binAt = 0;
};
} // namespace prisma
