#include "Processor.h"
#include "Editor.h"
using namespace juce;

const std::vector<Preset>& presets() {
    static const std::vector<Preset> p { { "Voz adelante", 45, 40, 1, 0, 80 }, { "Aire de estudio", 12, 65, 2, 2, 85 }, { "Sacar la manta", 60, 30, 0, 1, 60 }, { "Toque de máster", 12, 20, 1, 2, 30 } };
    return p;
}
const StringArray& cutNames(int k) { static const StringArray n[] = { { "Cuerpo", "Cara", "Filo" }, { "Seda", "Brillo", "Cristal" } }; return n[k]; }
String fmtAmount(int k, float v) { return v < .05f ? String("apagado") : "+" + String(prisma::kMax[k] * v / 100, 1).replaceCharacter('.', ',') + " dB"; }

static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l; const char* n[] = { "Foco", "Aire" }; const char* id[] = { "foco", "aire" }; const float d[] = { 45, 40 };
    for (int k = 0; k < 2; ++k) {
        l.add(std::make_unique<AudioParameterFloat>(ParameterID { id[k], 1 }, n[k], NormalisableRange<float>(0, 100), d[k], AudioParameterFloatAttributes()
            .withStringFromValueFunction([k](float v, int) { return fmtAmount(k, v); }).withValueFromStringFunction([k](const String& s) { return jlimit(0.f, 100.f, (float) (s.replaceCharacter(',', '.').retainCharacters("0123456789.").getDoubleValue() * 100 / prisma::kMax[k])); })));
        l.add(std::make_unique<AudioParameterChoice>(ParameterID { String("talla_") + id[k], 1 }, String("Talla de ") + n[k], cutNames(k), k == 0 ? 1 : 0));
    }
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "eses", 1 }, "Cuidar las eses", NormalisableRange<float>(0, 100), 80.f, AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(roundToInt(v)) + " %"; }).withValueFromStringFunction([](const String& s) { return s.replaceCharacter(',', '.').getFloatValue(); })));
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "igualar", 1 }, "Mismo volumen", true)); l.add(std::make_unique<AudioParameterBool>(ParameterID { "bypass", 1 }, tx("Oír original"), false));
    return l;
}

PrismaProcessor::PrismaProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", AudioChannelSet::stereo()).withOutput("Salida", AudioChannelSet::stereo())), state(*this, nullptr, "Prisma", layout()) {
    amount[0] = state.getRawParameterValue("foco"); amount[1] = state.getRawParameterValue("aire"); cut[0] = state.getRawParameterValue("talla_foco"); cut[1] = state.getRawParameterValue("talla_aire");
    guard = state.getRawParameterValue("eses"); match = state.getRawParameterValue("igualar"); bypass = state.getRawParameterValue("bypass");
    const auto c = prisma::Match::prior(); for (size_t i = 0; i < c.size(); ++i) learned[i] = c[i];
}
bool PrismaProcessor::isBusesLayoutSupported(const BusesLayout& l) const { const auto m = l.getMainOutputChannelSet(); return (m == AudioChannelSet::mono() || m == AudioChannelSet::stereo()) && l.getMainInputChannelSet() == m; }

void PrismaProcessor::prepareToPlay(double sr, int) {
    engine.set(readParams()); // antes de cargar el volumen aprendido, que depende de las tallas
    { const SpinLock::ScopedLockType l(pendingLock); if (hasPending) { engine.matching().load(pending); hasPending = false; } }
    engine.prepare(sr); setLatencySamples(engine.latency());
}
prisma::Params PrismaProcessor::readParams() const {
    prisma::Params p; for (int k = 0; k < 2; ++k) { p.amount[k] = amount[k]->load(); p.cut[k] = jlimit(0, 2, roundToInt(cut[k]->load())); }
    p.guard = guard->load(); p.match = match->load() > .5f; p.original = bypass->load() > .5f; return p;
}
void PrismaProcessor::processBlock(AudioBuffer<float>& b, MidiBuffer&) {
    ScopedNoDenormals nd; const int ch = jmin(2, getMainBusNumOutputChannels(), b.getNumChannels()); if (ch == 0 || b.getNumSamples() == 0) return;
    engine.set(readParams());
    if (const SpinLock::ScopedTryLockType l(pendingLock); l.isLocked() && hasPending) { engine.matching().load(pending); hasPending = false; }
    engine.process(b.getWritePointer(0), ch > 1 ? b.getWritePointer(1) : nullptr, b.getNumSamples());
    const auto& c = engine.matching().learned(); for (size_t i = 0; i < c.size(); ++i) learned[i].store(c[i], std::memory_order_relaxed);
    ++blocks;
}
void PrismaProcessor::set(const String& id, float v) { if (auto* p = state.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); } }
void PrismaProcessor::loadPreset(int i) { const auto& p = presets()[(size_t) i]; set("foco", p.foco); set("aire", p.aire); set("talla_foco", (float) p.cf); set("talla_aire", (float) p.ca); set("eses", p.guard); }

void PrismaProcessor::getStateInformation(MemoryBlock& m) {
    ValueTree t("PrismaEstado"); t.setProperty("w", uiW, nullptr); t.setProperty("h", uiH, nullptr);
    StringArray v; for (auto& c : learned) v.add(String(c.load(), 12, true)); t.setProperty("volumen", v.joinIntoString(" "), nullptr);
    t.appendChild(state.copyState(), nullptr); MemoryOutputStream o(m, false); t.writeToStream(o);
}
void PrismaProcessor::setStateInformation(const void* d, int n) {
    if (n <= 0) return; const auto t = ValueTree::readFromData(d, (size_t) n); if (!t.hasType("PrismaEstado") || t.getNumChildren() < 1 || !t.getChild(0).hasType(state.state.getType())) return;
    uiW = t.getProperty("w", 1080); uiH = t.getProperty("h", 680); state.replaceState(t.getChild(0).createCopy());
    const auto v = StringArray::fromTokens(t.getProperty("volumen").toString(), " ", {});
    if (v.size() == prisma::Match::kPairs) { const SpinLock::ScopedLockType l(pendingLock); for (int i = 0; i < v.size(); ++i) { pending[(size_t) i] = v[i].getDoubleValue(); learned[(size_t) i] = pending[(size_t) i]; } hasPending = true; }
}
AudioProcessorEditor* PrismaProcessor::createEditor() { return new PrismaEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PrismaProcessor(); }
