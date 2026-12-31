#include "Editor.h"
#include "BinaryData.h"
using namespace juce;

static const Colour bg(0xff0d0711), ink(0xfff6eef4), dim(0xffc3b4c4), line(0x2ef6eef4), field(0xff1b1020), dark(0xff1b0f1f), sibil(0xff4fc8ff);
static const Colour kCol[2][3] = { { Colour(0xffffc566), Colour(0xffff5a2e), Colour(0xfff01657) }, { Colour(0xffa9ffc4), Colour(0xff33c6ff), Colour(0xff7a46ff) } };
static const Colour kAccent[2] = { Colour(0xffff7a3c), Colour(0xff4fc8ff) };

//==============================================================================
Look::Look() {
    title = Typeface::createSystemTypefaceFor(datos::ArchivoTitulo_ttf, datos::ArchivoTitulo_ttfSize); text = Typeface::createSystemTypefaceFor(datos::ArchivoTexto_ttf, datos::ArchivoTexto_ttfSize);
    setColour(ComboBox::textColourId, ink); setColour(PopupMenu::textColourId, ink); setColour(PopupMenu::backgroundColourId, field); setColour(ResizableWindow::backgroundColourId, bg);
}
static void chevron(Graphics& g, float x, float y, bool up) { Path p; const float s = up ? -1.f : 1.f; p.startNewSubPath(x - 4.5f, y - 2.3f * s); p.lineTo(x, y + 2.3f * s); p.lineTo(x + 4.5f, y - 2.3f * s); g.strokePath(p, PathStrokeType(2, PathStrokeType::mitered, PathStrokeType::rounded)); }
static void pill(Graphics& g, Rectangle<float> r, Colour fill, Colour edge, bool focus) { const auto q = r.reduced(.5f); g.setColour(fill); g.fillRoundedRectangle(q, q.getHeight() / 2); g.setColour(edge); g.drawRoundedRectangle(q, q.getHeight() / 2, 1); if (focus) { g.setColour(ink); g.drawRoundedRectangle(r.reduced(1.5f), r.getHeight() / 2 - 1.5f, 2); } }
void Look::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c) { pill(g, { (float) w, (float) h }, c.isMouseOver(true) ? field.brighter(.12f) : field, line, c.hasKeyboardFocus(true)); g.setColour(ink); chevron(g, (float) w - 20, (float) h / 2, false); }
void Look::drawComboBoxTextWhenNothingSelected(Graphics& g, ComboBox& c, Label& l) { g.setColour(dim); g.setFont(body(16)); g.drawText(c.getTextWhenNothingSelected(), l.getBounds().withTrimmedLeft(5), Justification::centredLeft); }
void Look::positionComboBoxText(ComboBox& c, Label& l) { l.setBounds(10, 0, c.getWidth() - 40, c.getHeight()); l.setFont(getComboBoxFont(c)); }
void Look::drawPopupMenuBackground(Graphics& g, int w, int h) { g.fillAll(field); g.setColour(ink.withAlpha(.25f)); g.drawRect(0, 0, w, h); }
void Look::drawPopupMenuItem(Graphics& g, const Rectangle<int>& r, bool, bool, bool hi, bool ticked, bool, const String& t, const String&, const Drawable*, const Colour*) {
    if (hi) { g.setColour(ink); g.fillRect(r); } g.setColour(hi ? dark : ink); if (ticked) g.fillEllipse((float) r.getX() + 9, (float) r.getCentreY() - 3, 6, 6);
    g.setFont(body(16)); g.drawFittedText(t, r.withTrimmedLeft(24).withTrimmedRight(8), Justification::centredLeft, 1);
}
void Look::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    const auto r = b.getLocalBounds().toFloat(); const bool on = b.getToggleState();
    if (b.getProperties().contains("talla")) { const auto c = kAccent[(int) b.getProperties()["talla"]]; pill(g, r, ink.withAlpha(over ? .08f : 0.f), on ? c : Colours::transparentBlack, b.hasKeyboardFocus(false)); return; }
    pill(g, r, on ? ink : field.brighter(down ? .2f : over ? .12f : 0.f), on ? ink : line, b.hasKeyboardFocus(false));
}
void Look::drawButtonText(Graphics& g, TextButton& b, bool, bool) {
    const bool cut = b.getProperties().contains("talla"), drop = b.getProperties().contains("menu"), on = b.getToggleState(); g.setColour(cut ? (on ? ink : dim) : on ? dark : ink); g.setFont(body(cut ? 15.f : 16.f));
    auto r = b.getLocalBounds(); if (drop) { chevron(g, (float) r.getRight() - 21, (float) r.getCentreY(), on); r.removeFromRight(24); } g.drawFittedText(b.getButtonText(), r.reduced(4, 0), Justification::centred, 1);
}
void Look::drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s) {
    const float cy = (float) y + (float) h / 2; ColourGradient c(kCol[0][1], (float) x, cy, kCol[1][1], (float) (x + w), cy, false); c.addColour(.5, Colour(0xffffe9d2)); g.setGradientFill(c); g.fillRoundedRectangle((float) x, cy - 1, (float) w, 2, 1);
    g.setColour(ink); g.fillEllipse(Rectangle<float>(22, 22).withCentre({ pos, cy })); if (s.hasKeyboardFocus(false)) g.drawEllipse(Rectangle<float>(28, 28).withCentre({ pos, cy }), 2);
}

//==============================================================================
Ring::Ring(int which, const Look& l) : k(which), look(l) { setSliderStyle(RotaryHorizontalVerticalDrag); setTextBoxStyle(NoTextBox, true, 0, 0); setMouseCursor(MouseCursor::UpDownResizeCursor); setMouseClickGrabsKeyboardFocus(false); setDoubleClickReturnValue(true, 0); setTitle(k == 0 ? "Foco" : "Aire"); }
void Ring::mouseDown(const MouseEvent&) { grab(); }
void Ring::mouseDrag(const MouseEvent& e) { moveBy((e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (e.mods.isShiftDown() ? 8. : 2.2)); }
void Ring::paint(Graphics& g) {
    const float n = (float) jmin(getWidth(), getHeight()), c = n / 2, r = n * .44f, v = (float) getValue() / 100, a0 = -.75f * MathConstants<float>::pi, a1 = .75f * MathConstants<float>::pi, a = a0 + (a1 - a0) * v;
    Path back; back.addCentredArc(c, c, r, r, 0, a0, a1, true); g.setColour(ink.withAlpha(.14f)); g.strokePath(back, PathStrokeType(1.5f, PathStrokeType::curved, PathStrokeType::rounded));
    if (v > .001f) {
        Path p; p.addCentredArc(c, c, r, r, 0, a0, a, true); auto grad = [&](float al) { ColourGradient q(kCol[k][0].withAlpha(al), c - r, c + r, kCol[k][2].withAlpha(al), c + r, c - r, false); q.addColour(.5, kCol[k][1].withAlpha(al)); return q; };
        for (int i = 6; i > 0; --i) { g.setGradientFill(grad(.075f)); g.strokePath(p, PathStrokeType(2.8f + 2.1f * (float) i, PathStrokeType::curved, PathStrokeType::rounded)); }
        g.setGradientFill(grad(1)); g.strokePath(p, PathStrokeType(3, PathStrokeType::curved, PathStrokeType::rounded));
    }
    g.setColour(Colours::white); g.fillEllipse(Rectangle<float>(10, 10).withCentre({ c + r * std::sin(a), c - r * std::cos(a) }));
    g.setColour(ink); g.setFont(look.big(23)); g.drawText(getTitle(), Rectangle<float>(0, c - 25, n, 26), Justification::centred, false);
    g.setColour(dim); g.setFont(look.body(16)); g.drawText(fmtAmount(k, (float) getValue()), Rectangle<float>(0, c + 1, n, 20), Justification::centred, false);
    if (hasKeyboardFocus(false)) { g.setColour(ink); g.drawEllipse(getLocalBounds().toFloat().reduced(1), 2); }
}

//==============================================================================
Panel::Panel(PrismaEditor& e) : foco(0, e.look), aire(1, e.look), ed(e) {
    auto& s = e.proc.state; setTitle("Controles"); setFocusContainerType(FocusContainerType::focusContainer);
    for (int i = 0; i < (int) presets().size(); ++i) preset.addItem(tx(presets()[(size_t) i].name), i + 1);
    preset.setTextWhenNothingSelected("A tu manera"); preset.setTitle("Punto de partida"); preset.onChange = [this] { if (const int i = preset.getSelectedId(); i > 0) ed.proc.loadPreset(i - 1); };
    guard.setSliderStyle(Slider::LinearHorizontal); guard.setTextBoxStyle(Slider::NoTextBox, true, 0, 0); guard.setTitle("Cuidar las eses"); guard.setMouseCursor(MouseCursor::PointingHandCursor); guard.onValueChange = [this] { repaint(); };
    original.setButtonText(tx("Oír original")); match.setButtonText("Mismo volumen"); original.setClickingTogglesState(true); match.setClickingTogglesState(true);
    for (Component* c : std::initializer_list<Component*> { &preset, &foco, &aire, &guard, &original, &match }) { c->setMouseClickGrabsKeyboardFocus(false); addAndMakeVisible(c); }
    for (int k = 0; k < 2; ++k) {
        auto* p = s.getParameter(k == 0 ? "talla_foco" : "talla_aire");
        cutAtt.push_back(std::make_unique<ParameterAttachment>(*p, [this, k](float v) { for (int i = 0; i < 3; ++i) cuts[k][i].setToggleState(roundToInt(v) == i, dontSendNotification); }));
        for (int i = 0; i < 3; ++i) { auto& b = cuts[k][i]; b.setButtonText(cutNames(k)[i]); b.getProperties().set("talla", k); b.setMouseClickGrabsKeyboardFocus(false); b.onClick = [this, k, i] { cutAtt[(size_t) k]->setValueAsCompleteGesture((float) i); }; addAndMakeVisible(b); }
        cutAtt.back()->sendInitialUpdate();
    }
    sf = std::make_unique<SA>(s, "foco", foco); sa = std::make_unique<SA>(s, "aire", aire); sg = std::make_unique<SA>(s, "eses", guard); bo = std::make_unique<BA>(s, "bypass", original); bm = std::make_unique<BA>(s, "igualar", match);
    for (auto* r : { &foco, &aire }) r->setDoubleClickReturnValue(true, 0);
}
void Panel::resized() {
    auto r = getLocalBounds().reduced(18, 14); auto a = r.removeFromTop(44); a.removeFromLeft(146); preset.setBounds(a); r.removeFromTop(12);
    auto d = r.removeFromTop(182); const int half = d.getWidth() / 2;
    for (int k = 0; k < 2; ++k) { auto c = k == 0 ? d.removeFromLeft(half - 3) : d.withTrimmedLeft(3); (k == 0 ? foco : aire).setBounds(c.removeFromTop(138).withSizeKeepingCentre(138, 138)); const int w = c.getWidth() / 3; for (int i = 0; i < 3; ++i) cuts[k][i].setBounds(c.removeFromLeft(w).reduced(0, 3)); }
    r.removeFromTop(10); r.removeFromTop(22); guard.setBounds(r.removeFromTop(34).expanded(4, 0)); r.removeFromTop(8); curveArea = r.removeFromTop(98); r.removeFromTop(10); waveArea = r.removeFromTop(46); r.removeFromTop(12);
    auto b = r.removeFromTop(44); original.setBounds(b.removeFromLeft(b.getWidth() / 2 - 4)); b.removeFromLeft(8); match.setBounds(b); first = true;
}
void Panel::refresh() {
    const auto p = ed.proc.readParams(); const double sr = ed.proc.getSampleRate() > 0 ? ed.proc.getSampleRate() : 48000; bool same = !first && sr == curveRate && p.guard == shown.guard; for (int k = 0; k < 2; ++k) same &= p.amount[k] == shown.amount[k] && p.cut[k] == shown.cut[k];
    if (!same) {
        first = false; shown = p; curveRate = sr; curve.clear(); const auto a = curveArea.toFloat(); for (int i = 0; i <= 120; ++i) { const double f = 60 * std::pow(20000. / 60, i / 120.); const float x = a.getX() + a.getWidth() * (float) i / 120, y = a.getBottom() - 26 - (float) prisma::response(jmin(f, sr * .499), sr, p) / 20 * (a.getHeight() - 34); i ? curve.lineTo(x, y) : curve.startNewSubPath(x, y); }
        int id = 0; for (int i = 0; i < (int) presets().size(); ++i) { const auto& q = presets()[(size_t) i]; if (std::abs(q.foco - p.amount[0]) < .05f && std::abs(q.aire - p.amount[1]) < .05f && q.cf == p.cut[0] && q.ca == p.cut[1] && std::abs(q.guard - p.guard) < .05f) id = i + 1; }
        if (preset.getSelectedId() != id) preset.setSelectedId(id, dontSendNotification); repaint(curveArea.expanded(4));
    }
    if (const auto w = ed.proc.engine.written.load(std::memory_order_acquire) / 3; w != seen) { seen = w; repaint(waveArea); }
}
void Panel::paint(Graphics& g) {
    const auto r = getLocalBounds().toFloat().reduced(.5f); g.setColour(Colour(0xf2120a17)); g.fillRoundedRectangle(r, 22); g.setColour(line); g.drawRoundedRectangle(r, 22, 1);
    g.setColour(ink); g.setFont(ed.look.body(16)); g.drawText("Punto de partida", 18, 14, 140, 44, Justification::centredLeft); const int gy = guard.getY() - 22; g.drawText("Cuidar las eses", 18, gy, 200, 22, Justification::centredLeft);
    const int gv = roundToInt(guard.getValue()); g.setColour(dim); g.drawText(gv ? String(gv) + " %" : String("apagado"), getWidth() - 118, gy, 100, 22, Justification::centredRight);
    paintCurve(g); paintWave(g);
}
void Panel::paintCurve(Graphics& g) {
    if (!g.clipRegionIntersects(curveArea.expanded(4))) return; const auto a = curveArea.toFloat(); g.setFont(ed.look.body(13));
    for (int v : { 0, 6, 12 }) { const float y = a.getBottom() - 26 - (float) v / 20 * (a.getHeight() - 34); g.setColour(ink.withAlpha(.12f)); g.fillRect(a.getX(), y - .5f, a.getWidth(), 1.f); g.setColour(dim); g.drawText(v ? "+" + String(v) + " dB" : String("0"), Rectangle<float>(a.getX(), y - 17, 60, 16), Justification::centredLeft, false); }
    for (auto [f, t] : std::initializer_list<std::pair<double, const char*>> { { 100, "100" }, { 1000, "1 kHz" }, { 5000, "5 kHz" }, { 15000, "15 kHz" } }) g.drawText(t, Rectangle<float>(60, 16).withCentre({ a.getX() + a.getWidth() * (float) (std::log(f / 60) / std::log(20000. / 60)), a.getBottom() - 9 }), Justification::centred, false);
    ColourGradient c(Colours::white, a.getX() + a.getWidth() * .3f, 0, kAccent[1], a.getRight(), 0, false); c.addColour(.5, kAccent[0]); g.setGradientFill(c); g.strokePath(curve, PathStrokeType(3, PathStrokeType::curved, PathStrokeType::rounded));
}
void Panel::paintWave(Graphics& g) { // los últimos segundos; en celeste, donde encontró una ese
    if (!g.clipRegionIntersects(waveArea)) return; const auto& e = ed.proc.engine; const auto a = waveArea.toFloat(); const int n = waveArea.getWidth() / 3; float top = .02f, v[256] {}, s[256] {};
    for (int i = 0; i < n && i < 256; ++i) { const juce::int64 k = (juce::int64) seen - n + i; if (k < 0) continue; for (int j = 0; j < 3; ++j) { const auto z = (size_t) (k * 3 + j) % prisma::Engine::kBins; v[i] = jmax(v[i], e.peaks[z].load(std::memory_order_relaxed)); s[i] = jmax(s[i], e.esses[z].load(std::memory_order_relaxed)); } top = jmax(top, v[i]); }
    for (int i = 0; i < n && i < 256; ++i) { const float h = jmax(.7f, v[i] / top * a.getHeight() * .48f); g.setColour(s[i] > .5f ? sibil : ink.withAlpha(.35f + .65f * (float) i / (float) n)); g.fillRect(a.getX() + (float) i * 3, a.getCentreY() - h, 2.f, h * 2); }
}

//==============================================================================
void Stage::mouseDown(const MouseEvent& e) { which = e.position.y < (float) getHeight() * Escena::kStage / 2 ? 1 : 0; held = which ? &ed.panel.aire : &ed.panel.foco; moved = false; }
void Stage::mouseDrag(const MouseEvent& e) {
    if (held == nullptr) return; const int d = e.getDistanceFromDragStartY(); if (!moved) { if (std::abs(d) <= 3) return; moved = true; held->grab(); }
    held->moveBy((which ? -d : d) / ((double) getHeight() * Escena::kStage) * 220 * (e.mods.isShiftDown() ? .25 : 1)); until = Time::getMillisecondCounterHiRes() + 900; repaint();
}
void Stage::mouseUp(const MouseEvent&) { if (held != nullptr && moved) held->release(); held = nullptr; }
void Stage::mouseDoubleClick(const MouseEvent&) { ed.openPanel(!ed.panel.isVisible()); }
void Stage::tick(double ms) { const float a = ms < until ? 1.f : jmax(0.f, 1 - (float) (ms - until) / 400); if (a != alpha) { alpha = a; repaint(getLocalBounds().removeFromBottom(70)); } }
void Stage::paint(Graphics& g) {
    if (!ed.scene.ready) { // sin placa de video compatible: la misma idea, quieta
        g.fillAll(bg); const auto c = Point<float>((float) getWidth() * .42f, (float) getHeight() * .4f); const float r = (float) getWidth(); const auto p = ed.proc.readParams();
        for (int k = 0; k < 2; ++k) for (int i = 0; i < 40; ++i) { const float t = (float) i / 40, a = (k ? -1.f : 1.f) * (.06f + t * .7f * p.amount[k] / 100), w = .7f * p.amount[k] / 100 / 40; Path f; f.addTriangle(c, c + Point<float>(std::cos(a), std::sin(a)) * r, c + Point<float>(std::cos(a + w * 1.3f), std::sin(a + w * 1.3f)) * r); g.setColour((t < .5f ? kCol[k][0].interpolatedWith(kCol[k][1], t * 2) : kCol[k][1].interpolatedWith(kCol[k][2], t * 2 - 1)).withAlpha(.7f)); g.fillPath(f); }
        g.setColour(Colours::white); g.drawLine(0, c.y, (float) getWidth(), c.y, 4); g.setFont(ed.look.big(40)); g.drawText("Prisma", 24, 16, 300, 44, Justification::centredLeft);
    }
    if (alpha > 0) { g.setColour(ink.withAlpha(alpha)); g.setFont(ed.look.big(20)); g.drawText(String(which ? "Aire " : "Foco ") + fmtAmount(which, ed.proc.get(which ? "aire" : "foco")), getLocalBounds().removeFromBottom(52).removeFromTop(28), Justification::centred, false); }
}

//==============================================================================
PrismaEditor::PrismaEditor(PrismaProcessor& p) : AudioProcessorEditor(p), proc(p), vblank(this, [this] { tick(); }) {
    setLookAndFeel(&look); setOpaque(true); hist.fill(.35f); last = Time::getMillisecondCounterHiRes(); const auto q = p.readParams(); view[2] = (float) q.cut[0]; view[3] = (float) q.cut[1];
    addAndMakeVisible(stage); stage.addAndMakeVisible(menu); stage.addChildComponent(panel); menu.getProperties().set("menu", true); menu.setMouseClickGrabsKeyboardFocus(false); menu.setMouseCursor(MouseCursor::PointingHandCursor); menu.onClick = [this] { openPanel(!panel.isVisible()); };
    const int w = p.uiW, h = p.uiH; panel.setSize(Panel::kW, Panel::kH);
    scene.context.setOpenGLVersionRequired(OpenGLContext::openGL3_2); scene.context.setRenderer(&scene); scene.context.setContinuousRepainting(false); scene.context.attachTo(stage);
    setResizable(true, true); setResizeLimits(640, 440, 2400, 1500); setSize(w, h);
}
PrismaEditor::~PrismaEditor() { scene.context.detach(); setLookAndFeel(nullptr); }
void PrismaEditor::openPanel(bool on) { panel.setVisible(on); menu.setToggleState(on, dontSendNotification); if (on) panel.refresh(); }
bool PrismaEditor::keyPressed(const KeyPress& k) { if (k == KeyPress::escapeKey && panel.isVisible()) { openPanel(false); return true; } return false; } // el resto (espacio incluido) sigue de largo hacia FL
void PrismaEditor::resized() {
    stage.setBounds(getLocalBounds()); proc.uiW = getWidth(); proc.uiH = getHeight(); menu.setBounds(getWidth() - 24 - 132, 16, 132, 44);
    const float s = jmin(1.f, (float) (getHeight() - 72 - 16) / (float) Panel::kH); panel.setBounds(0, 0, Panel::kW, Panel::kH); panel.setTransform(AffineTransform::scale(s).translated((float) getWidth() - 24 - (float) Panel::kW * s, 72)); lettersScale = 0;
}
void PrismaEditor::tick() {
    if (getWidth() == 0) return; const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jmin(.1, (ms - last) / 1000), k = 1 - std::exp(-dt * 9); last = ms; time += dt;
    if (const float s = (float) (scene.context.isAttached() ? scene.context.getRenderingScale() : 1.); s != lettersScale) { lettersScale = s; scene.setSize(getWidth(), getHeight(), s); }
    auto& e = proc.engine; const auto b = proc.blocks.load(); if (b != lastBlocks) { lastBlocks = b; lastAlive = ms; } const juce::int64 w = e.written.load(std::memory_order_acquire); const bool alive = ms - lastAlive < 250;
    auto bin = [&](const auto& a, juce::int64 i) { return i < 0 || w - i > prisma::Engine::kBins - 8 ? 0.f : a[(size_t) i % prisma::Engine::kBins].load(std::memory_order_relaxed); };
    auto at = [&](const auto& a, double lag) { const double x = (double) w - 1 - lag * 100; const auto i = (juce::int64) std::floor(x); const float f = (float) (x - (double) i); return bin(a, i) * (1 - f) + bin(a, i + 1) * f; };
    const float now = jmax(bin(e.peaks, w - 1), bin(e.peaks, w - 2), bin(e.peaks, w - 3)); top = jmax(now, .02f, top * std::exp(-dt / 20)); if (alive && now > .0008f) lastSound = ms;
    const bool playing = alive && ms - lastSound < 700; idle += ((playing ? 0.f : 1.f) - idle) * k;
    // La voz entra casi de golpe por la izquierda y sale despacio por los abanicos.
    for (int i = 0; i < 64; ++i) { const double lag = i >= 32 ? (63 - i) * .0025 : .0775 + (32 - i) * .022; const float v = std::pow(jlimit(0.f, 1.f, at(e.peaks, lag) / top), .7f), r = .34f + .05f * (float) std::sin(time * .9 + i * .25); hist[(size_t) i] += (v * (1 - idle) + r * idle - hist[(size_t) i]) * jmin(1.f, dt * 28); }
    duck += ((playing ? at(e.esses, 0) : 0.f) - duck) * jmin(1.f, dt * 30);
    const auto p = proc.readParams(); for (int i = 0; i < 2; ++i) { view[i] += ((p.original ? 0.f : p.amount[i] / 100) - view[i]) * k; view[2 + i] += ((float) p.cut[i] - view[2 + i]) * k * .7f; }
    Escena::Frame f; f.time = (float) std::fmod(time, 6000.); f.foco = view[0]; f.aire = view[1]; f.cf = view[2]; f.ca = view[3]; f.duck = duck; f.guard = p.guard / 100; f.level = hist; scene.setFrame(f);
    if (panel.isVisible()) panel.refresh(); stage.tick(ms); scene.context.triggerRepaint();
}
