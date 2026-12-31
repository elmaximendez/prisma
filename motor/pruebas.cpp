// Pruebas del motor. Con `procesar` pasa un archivo por el motor (lo usa comparar.js).
#include "Prisma.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
using namespace prisma; static int bad = 0;
static void ok(bool c, const char* s, double v = NAN) { std::printf("%s %s", c ? "OK   " : "MAL  ", s); if (std::isfinite(v)) std::printf(" (%.3g)", v); std::puts(""); bad += !c; }
static std::unique_ptr<Engine> mk(const Params& p, double sr = 48000) { auto e = std::make_unique<Engine>(); e->set(p); e->prepare(sr); return e; }
static std::vector<float> run(Engine& e, std::vector<float> x, int blk = 256) { for (size_t i = 0; i < x.size(); i += (size_t) blk) e.process(x.data() + i, nullptr, (int) std::min((size_t) blk, x.size() - i)); return x; }
static std::vector<float> noise(int n, float g = .2f) { std::vector<float> x((size_t) n); unsigned s = 9; for (auto& v : x) { s = s * 1664525u + 1013904223u; v = ((float) (s >> 8) / 8388608.f - 1) * g; } return x; }
static double rms(const std::vector<float>& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i]; return std::sqrt(s / (double) (b - a)); }
int main(int argc, char** argv) {
    if (argc > 9 && !std::strcmp(argv[1], "procesar")) {
        std::FILE* f = std::fopen(argv[2], "rb"); if (!f) return 1; std::vector<float> x; float v; while (std::fread(&v, 4, 1, f) == 1) x.push_back(v); std::fclose(f);
        Params p; p.amount[0] = (float) std::atof(argv[5]); p.amount[1] = (float) std::atof(argv[6]); p.cut[0] = std::atoi(argv[7]); p.cut[1] = std::atoi(argv[8]); p.guard = (float) std::atof(argv[9]); p.match = false;
        const double sr = std::atof(argv[4]); auto e = mk(p, sr); const int l = e->latency(); x.resize(x.size() + (size_t) l); run(*e, x); // primera pasada: aprende el nivel, como un loop
        auto y = run(*e, x); f = std::fopen(argv[3], "wb"); if (!f) return 1; std::fwrite(y.data() + l, 4, y.size() - (size_t) l, f); std::fclose(f); std::printf("%.4f", 20 * std::log10(e->matchGain())); return 0;
    }
    const auto x = noise(96000);
    { Params p; p.amount[0] = p.amount[1] = 0; auto e = mk(p); const auto y = run(*e, x); double d = 0; const size_t l = (size_t) e->latency(); for (size_t i = l; i < y.size(); ++i) d = std::max(d, (double) std::abs(y[i] - x[i - l])); ok(d == 0, "con todo en cero sale igual que entra", d); ok(l == 192, "latencia de 4 ms", (double) l); }
    { Params p; p.original = true; auto e = mk(p); const auto y = run(*e, x); double d = 0; const size_t l = (size_t) e->latency(); for (size_t i = l; i < y.size(); ++i) d = std::max(d, (double) std::abs(y[i] - x[i - l])); ok(d == 0, "Oír original es el audio intacto", d); }
    for (double sr : { 44100., 48000., 96000., 192000. }) for (double f : { 100., 1000., 5000., 15000. }) {
        Params p; p.guard = 0; p.match = false; auto e = mk(p, sr); std::vector<float> s((size_t) (sr / 2)); for (size_t i = 0; i < s.size(); ++i) s[i] = .1f * (float) std::sin(kTau * f * (double) i / sr);
        const auto y = run(*e, s); const size_t a = s.size() / 2; const double g = 20 * std::log10(rms(y, a, s.size()) / rms(s, a, s.size())), r = response(f, sr, p); if (std::abs(g - r) > .05) { ok(false, "la respuesta coincide con la curva", g - r); }
    }
    ok(true, "la curva dibujada es la que suena, de 44,1 a 192 kHz");
    { Params p; auto a = mk(p), b = mk(p); const auto u = run(*a, x, 64), v = run(*b, x, 1777); double d = 0; for (size_t i = 0; i < u.size(); ++i) d = std::max(d, (double) std::abs(u[i] - v[i])); ok(d < 2e-3, "el tamaño de bloque no cambia el sonido", d); }
    { // mover todo de golpe no hace clics: seno grave, donde un salto se nota
        Params p; auto e = mk(p); std::vector<float> s(96000); for (size_t i = 0; i < s.size(); ++i) s[i] = .4f * (float) std::sin(kTau * 100 * (double) i / 48000); double j = 0; float prev = 0, prev2 = 0;
        for (size_t i = 0; i < s.size(); i += 256) { if (i / 256 % 40 == 20) { p.amount[0] = p.amount[0] > 50 ? 0 : 100; p.amount[1] = 100 - p.amount[0]; p.cut[0] = (p.cut[0] + 1) % 3; p.cut[1] = (p.cut[1] + 1) % 3; p.original = !p.original; p.guard = 100 - p.guard; e->set(p); } const int n = (int) std::min<size_t>(256, s.size() - i); e->process(&s[i], nullptr, n); if (i > 2048) for (int k = 0; k < n; ++k) { j = std::max(j, (double) std::abs(s[i + (size_t) k] - 2 * prev + prev2)); prev2 = prev; prev = s[i + (size_t) k]; } else { prev = s[i + 255]; prev2 = s[i + 254]; } }
        ok(j < .003, "sin clics al mover todo de golpe", j); }
    { Params p; p.amount[0] = p.amount[1] = 100; auto e = mk(p); auto z = noise(480000, 1.f); z[5000] = NAN; z[6000] = INFINITY; const auto y = run(*e, z); double m = 0; bool f = true; for (float v : y) { f &= std::isfinite(v) != 0; m = std::max(m, (double) std::abs(v)); } ok(f, "aguanta audio roto"); ok(rms(y, 240000, 480000) < 1.1 * rms(noise(480000, 1.f), 240000, 480000), "al máximo no sube el volumen", rms(y, 240000, 480000)); }
    { Params p; auto e = mk(p); auto z = noise(480000); run(*e, z); const auto c = e->matching().learned(); auto f = mk(p); f->matching().load(c); ok(std::abs(f->matchGain() - e->matchGain()) < 1e-9, "recuerda el volumen aprendido"); Match::Cov k; k.fill(NAN); f->matching().load(k); ok(std::isfinite(f->matchGain()), "ignora un volumen guardado roto"); }
    { Params p; auto e = mk(p); auto l = noise(480000), r = l; const auto t = std::chrono::steady_clock::now(); for (int i = 0; i < 480000; i += 480) e->process(&l[(size_t) i], &r[(size_t) i], 480); const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); ok(s < .5, "CPU en % de un núcleo, estéreo a 48 kHz", s * 10); }
    std::puts(bad ? "HAY FALLAS" : "TODO OK"); return bad != 0;
}
