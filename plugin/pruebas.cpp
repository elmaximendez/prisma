// Pruebas del plugin. Con --ver abre la pantalla con una voz sonando y guarda capturas (Linux).
#include "Editor.h"
#include <iostream>
using namespace juce;
struct Voice { // vocales y eses sintéticas
    double sr = 48000, ph = 0; int64 n = 0; Random r { 7 }; float hp = 0; std::vector<float> file;
    float next() {
        if (!file.empty()) return file[(size_t) (n++ % (int64) file.size())];
        const double t = std::fmod((double) n++ / sr, 9.6); static const double s[] = { .1, 1.15, 1.9, 3.2, 3.85, 5.3, 5.95, 6.7, 7.35, 9.6 }; static const int m[] = { 57, 60, 64, 62, 60, 55, 57, 64, 62 }; int i = 0; while (i < 8 && t >= s[i + 1]) ++i;
        const double u = t - s[i], len = s[i + 1] - s[i] - .06; if (t < s[0] || u > len) return 0; const double f = 440 * std::exp2((m[i] - 69) / 12.); ph += 6.2831853 * f / sr; double x = 0; for (int h = 1; h < 26 && h * f < 9000; ++h) x += (.05 + std::exp(-std::pow((h * f - 700) / 260, 2)) + .3 * std::exp(-std::pow((h * f - 2900) / 400, 2))) / std::pow(h, .4) * std::sin(h * ph);
        const float w = r.nextFloat() * 2 - 1, nz = w - hp; hp = w; return (float) (x * .22 * jmin(1., u / .04) * jmin(1., (len - u) / .08)) + (u < .1 && i % 2 == 0 ? nz * .10f : 0.f);
    }
};
struct Win : DocumentWindow { explicit Win(Component* c) : DocumentWindow("Prisma", Colours::black, 0) { setUsingNativeTitleBar(false); setTitleBarHeight(0); setContentOwned(c, true); setTopLeftPosition(0, 0); setVisible(true); } BorderSize<int> getBorderThickness() const override { return {}; } BorderSize<int> getContentComponentBorder() const override { return {}; } };
struct App : JUCEApplication, private Timer, private Thread {
    App() : Thread("audio") {}
    const String getApplicationName() override { return "PrismaPruebas"; } const String getApplicationVersion() override { return "1"; }
    std::unique_ptr<PrismaProcessor> p; std::unique_ptr<Win> w; int bad = 0; String args; std::vector<float> file; bool quiet = false;
    void ok(bool c, const char* s) { std::cout << (c ? "OK    " : "MAL   ") << s << std::endl; bad += !c; }
    static AudioBuffer<float> play(PrismaProcessor& q, int n, int blk) { Voice v; AudioBuffer<float> o(2, n); for (int i = 0; i < n; ++i) { const float x = v.next(); o.setSample(0, i, x); o.setSample(1, i, x * .8f); } MidiBuffer m; for (int i = 0; i < n; i += blk) { float* c[] = { o.getWritePointer(0, i), o.getWritePointer(1, i) }; AudioBuffer<float> b(c, 2, jmin(blk, n - i)); q.processBlock(b, m); } return o; }
    static float diff(const AudioBuffer<float>& a, const AudioBuffer<float>& b, int lag = 0) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = lag; i < a.getNumSamples(); ++i) d = jmax(d, std::abs(a.getSample(c, i) - b.getSample(c, i - lag))); return d; }
    void tests() {
        constexpr int n = 96000; auto mk = [] { auto q = std::make_unique<PrismaProcessor>(); q->setPlayConfigDetails(2, 2, 48000, 512); q->prepareToPlay(48000, 512); return q; };
        AudioBuffer<float> dry(2, n); { Voice v; for (int i = 0; i < n; ++i) { const float x = v.next(); dry.setSample(0, i, x); dry.setSample(1, i, x * .8f); } }
        { auto q = mk(); const int l = q->getLatencySamples(); ok(l == 192, "avisa 4 ms de latencia"); const auto a = play(*q, n, 512); ok(diff(a, dry, l) > .01f, "recién abierto ya da brillo"); auto z = mk(); ok(diff(a, play(*z, n, 3000)) < 2e-3f, "acepta bloques más grandes que los avisados"); }
        { auto q = mk(); q->set("bypass", 1); q->prepareToPlay(48000, 512); ok(diff(play(*q, n, 512), dry, 192) == 0, "Oír original es el audio intacto"); }
        { auto q = mk(); q->loadPreset(2); play(*q, n, 512); MemoryBlock m; q->getStateInformation(m); auto r = mk(); r->setStateInformation(m.getData(), (int) m.getSize()); r->prepareToPlay(48000, 512); q->prepareToPlay(48000, 512); ok(std::abs(r->get("foco") - 60) < .01f && r->get("talla_aire") == 1.f, "guarda y abre el proyecto"); ok(std::abs(r->engine.matchGain() - q->engine.matchGain()) < 1e-6, "abre con el mismo volumen"); r->setStateInformation("basura", 6); r->setStateInformation(m.getData(), (int) m.getSize() / 2); ok(std::abs(r->get("foco") - 60) < .01f, "ignora un estado roto"); }
        for (int k = 0; k < 2; ++k) { auto q = mk(); auto* a = q->state.getParameter(k ? "aire" : "foco"); a->setValueNotifyingHost(.37f); ok(std::abs(a->getValueForText(a->getCurrentValueAsText()) - .37f) < .006f, "el valor se puede escribir en dB"); }
        { auto t = std::make_unique<PrismaProcessor>(); auto l = t->getBusesLayout(); l.inputBuses.getReference(0) = l.outputBuses.getReference(0) = AudioChannelSet::mono(); ok(t->setBusesLayout(l), "acepta mono"); t->prepareToPlay(44100, 64); AudioBuffer<float> b(1, 64); b.clear(); MidiBuffer m; t->processBlock(b, m); ok(std::isfinite(b.getSample(0, 63)), "procesa mono"); }
        { auto q = mk(); for (int i = 0; i < 3; ++i) { std::unique_ptr<AudioProcessorEditor> e(q->createEditor()); static_cast<PrismaEditor*>(e.get())->openPanel(true); e->setSize(700 + i * 300, 460 + i * 200); Image im = e->createComponentSnapshot(e->getLocalBounds()); ok(im.isValid(), "abre y cierra la pantalla"); } }
    }
    String arg(const String& k) const { return args.fromFirstOccurrenceOf(k + "=", false, false).upToFirstOccurrenceOf(" ", false, false); }
    void initialise(const String& a) override {
        if (!a.contains("--ver")) { tests(); std::cout << (bad ? "HAY FALLAS" : "TODO OK") << std::endl; setApplicationReturnValue(bad); quit(); return; }
        args = a; quiet = a.contains("quieto"); if (arg("voz").isNotEmpty()) { MemoryBlock m; File(arg("voz")).loadFileAsData(m); file.assign((float*) m.getData(), (float*) m.getData() + m.getSize() / 4); }
        if (arg("escala").isNotEmpty()) Desktop::getInstance().setGlobalScaleFactor(arg("escala").getFloatValue());
        p = std::make_unique<PrismaProcessor>(); p->setPlayConfigDetails(2, 2, 48000, 512); p->prepareToPlay(48000, 512); if (arg("preset").isNotEmpty()) p->loadPreset(arg("preset").getIntValue()); if (arg("w").isNotEmpty()) { p->uiW = arg("w").getIntValue(); p->uiH = arg("h").getIntValue(); }
        auto* e = static_cast<PrismaEditor*>(p->createEditor()); if (arg("calidad").isNotEmpty()) e->scene.fixedQuality = arg("calidad").getFloatValue(); w = std::make_unique<Win>(e); if (a.contains("menu")) e->openPanel(true); startThread(); startTimer(arg("espera").isNotEmpty() ? arg("espera").getIntValue() : 5000);
    }
    void run() override { Voice v; v.file = file; AudioBuffer<float> b(2, 512); MidiBuffer m; double t = Time::getMillisecondCounterHiRes(); while (!threadShouldExit()) { for (int i = 0; i < 512; ++i) { const float x = quiet ? 0.f : v.next(); b.setSample(0, i, x); b.setSample(1, i, x); } p->processBlock(b, m); t += 512 / 48.; const double d = t - Time::getMillisecondCounterHiRes(); if (d > 0) wait((int) d); } }
    void timerCallback() override { stopTimer(); std::cout << "gl " << static_cast<PrismaEditor*>(w->getContentComponent())->scene.ready.load() << std::endl; ChildProcess c; c.start("import -window root " + arg("salida")); c.waitForProcessToFinish(20000); quit(); }
    void shutdown() override { stopThread(2000); w.reset(); p.reset(); }
};
START_JUCE_APPLICATION(App)
