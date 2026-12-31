#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Prisma.h"

inline juce::String tx(const char* utf8) { return juce::String::fromUTF8(utf8); }
juce::String fmtAmount(int k, float v); // k: 0 Foco, 1 Aire

struct Preset { const char* name; float foco, aire; int cf, ca; float guard; };
const std::vector<Preset>& presets();
const juce::StringArray& cutNames(int k);

class PrismaProcessor : public juce::AudioProcessor {
public:
    PrismaProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Prisma"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Inicial"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }

    float get(const char* id) const { return state.getRawParameterValue(id)->load(); }
    void set(const juce::String& id, float plainValue); // con gesto, para que el host lo grabe
    prisma::Params readParams() const;
    void loadPreset(int);

    juce::AudioProcessorValueTreeState state;
    int uiW = 1080, uiH = 680;
    prisma::Engine engine;
    std::atomic<juce::uint32> blocks { 0 };

private:
    std::atomic<float>*amount[2], *cut[2], *guard, *match, *bypass;
    // Volumen aprendido por "Mismo volumen": se guarda en el proyecto para que al abrirlo suene igual desde el primer segundo.
    std::array<std::atomic<double>, prisma::Match::kPairs> learned; prisma::Match::Cov pending {}; bool hasPending = false; juce::SpinLock pendingLock;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrismaProcessor)
};
