#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Processor.h"
#include "Escena.h"

struct Look : juce::LookAndFeel_V4 {
    Look();
    juce::Typeface::Ptr title, text;
    juce::Font big(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h)); }
    juce::Font body(float h) const { return juce::Font(juce::FontOptions(text).withHeight(h)); }
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override { return text; }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return body(16); }
    juce::Font getPopupMenuFont() override { return body(16); }
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawComboBoxTextWhenNothingSelected(juce::Graphics&, juce::ComboBox&, juce::Label&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius(juce::Slider&) override { return 11; }
};

// Anillo de luz: Foco o Aire. También lo mueve la escena cuando se arrastran los abanicos.
class Ring : public juce::Slider {
public:
    Ring(int which, const Look&);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override { release(); }
    void grab() { gesture = std::make_unique<ScopedDragNotification>(*this); from = getValue(); }
    void moveBy(double units) { if (gesture) setValue(juce::jlimit(0., 100., from + units), juce::sendNotificationSync); }
    void release() { gesture.reset(); }
private:
    const int k; const Look& look; std::unique_ptr<ScopedDragNotification> gesture; double from = 0;
};

class PrismaEditor;
class Panel : public juce::Component {
public:
    explicit Panel(PrismaEditor&);
    static constexpr int kW = 436, kH = 552;
    void paint(juce::Graphics&) override;
    void resized() override;
    void refresh(); // lo que cambia sin que nadie toque un control
    juce::Rectangle<int> curveArea, waveArea;
    Ring foco, aire; juce::Slider guard; juce::ComboBox preset; juce::TextButton cuts[2][3], original, match;
private:
    void paintCurve(juce::Graphics&); void paintWave(juce::Graphics&);
    PrismaEditor& ed; juce::uint32 seen = 0; juce::Path curve; double curveRate = 0; prisma::Params shown; bool first = true;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> sf, sa, sg; std::unique_ptr<BA> bo, bm; std::vector<std::unique_ptr<juce::ParameterAttachment>> cutAtt;
};

class Stage : public juce::Component {
public:
    explicit Stage(PrismaEditor& e) : ed(e) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void tick(double ms);
private:
    PrismaEditor& ed; Ring* held = nullptr; int which = 0; bool moved = false; double until = 0; float alpha = 0;
};

class PrismaEditor : public juce::AudioProcessorEditor {
public:
    explicit PrismaEditor(PrismaProcessor&);
    ~PrismaEditor() override;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff0d0711)); }
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void openPanel(bool);

    PrismaProcessor& proc; Look look; Escena scene; Stage stage { *this }; Panel panel { *this }; juce::TextButton menu { "Controles" };
private:
    void tick();
    float view[4] { 0, 0, 1, 0 }, idle = 1, duck = 0, top = .02f, lettersScale = 0; std::array<float, 64> hist; double last = 0, time = 0, lastAlive = 0, lastSound = 0; juce::uint32 lastBlocks = 0;
    juce::VBlankAttachment vblank;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrismaEditor)
};
