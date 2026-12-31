#include "Escena.h"
#include "Shader.h"
#include "Letras.h"
using namespace juce; using namespace juce::gl;

static const char* const kVert = "#version 150\nvoid main(){vec2 p=vec2(gl_VertexID%2,gl_VertexID/2)*4.-1.;gl_Position=vec4(p,0.,1.);}";

void Escena::setSize(int W, int H, float scale) {
    const float w = (float) jmax(1, W), h = jmax(1.f, (float) H * kStage), as = w / h, z = jmax(1.f, 1.45f / as), full = 2 * as * z - .16f * z, half = .47f; float t = 1, cap = .8f;
    auto glyph = [](char c) -> const Trazo& { for (auto& g : kTrazos) if (g.letra == c) return g; return kTrazos[0]; };
    auto adv = [](const Trazo& g, float u) { return ((float) g.avanceAngosto + (float) (g.avanceAncho - g.avanceAngosto) * u) / 1000; }; auto gap = [](float u) { return .1f + .1f * u; };
    auto side = [&](const char* s, float u) { float a = 0; int n = 0; for (; s[n]; ++n) a += adv(glyph(s[n]), u); return a + gap(u) * (float) (n - 1); };
    auto total = [&] { return cap * (side("PR", t) + side("SMA", t)) + 2 * half + 2 * .09f; };
    while (t > 0 && total() > full) t = jmax(0.f, t - .02f);
    while (cap > .2f && total() > full) cap -= .01f;
    const float x0 = -total() / 2, cx = x0 + cap * side("PR", t) + .09f + half, cy = .03f, d = jlimit(1.f, 2.f, scale);
    Letters L; L.w = jmin(4096, roundToInt(w * d)); L.h = jmax(1, roundToInt(h * (float) L.w / w)); L.z = z; L.cx = cx; L.cy = cy;
    Image im(Image::ARGB, L.w, L.h, true, SoftwareImageType()); const float k = (float) L.h / (2 * z), base = (z - (cy - cap / 2)) * k;
    {
        Graphics g(im); g.setColour(Colours::white);
        auto put = [&](const char* s, float at) {
            for (; *s; ++s) {
                const auto& q = glyph(*s); int i = 0; Path p; auto v = [&] { const float r = (float) q.angosto[i] + (float) (q.ancho[i] - q.angosto[i]) * t; ++i; return r / 1000 * cap * k; };
                auto pt = [&] { const float x = v(), y = v(); return Point<float>((float) L.w / 2 + at * k + x, base - y); };
                for (const char* o = q.ops; *o; ++o) { if (*o == 'M') p.startNewSubPath(pt()); else if (*o == 'L') p.lineTo(pt()); else if (*o == 'Q') { const auto a = pt(), b = pt(); p.quadraticTo(a, b); } else p.closeSubPath(); }
                g.fillPath(p); at += cap * (adv(q, t) + gap(t));
            }
        };
        put("PR", x0); put("SMA", cx + half + .09f);
    }
    L.px.resize((size_t) L.w * (size_t) L.h); { const Image::BitmapData b(im, Image::BitmapData::readOnly); for (int y = 0; y < L.h; ++y) for (int x = 0; x < L.w; ++x) L.px[(size_t) (y * L.w + x)] = ((PixelARGB*) b.getPixelPointer(x, y))->getAlpha(); }
    L.fresh = true; const ScopedLock l(lock); nextLetters = std::move(L); width = W; height = H;
}

void Escena::newOpenGLContextCreated() {
    auto p = std::make_unique<OpenGLShaderProgram>(context);
    if (!p->addVertexShader(kVert) || !p->addFragmentShader(kPrismaShader) || !p->link()) { Logger::writeToLog(p->getLastError()); return; }
    program = std::move(p); context.extensions.glGenVertexArrays(1, &vao); glGenTextures(1, &tex);
    { const ScopedLock l(lock); if (nextLetters.w == 0 && letters.w > 0) nextLetters = letters; nextLetters.fresh = nextLetters.w > 0; }
    count = 0; ready = true;
}
void Escena::openGLContextClosing() {
    ready = false; program.reset(); buffer.release(); if (tex != 0) glDeleteTextures(1, &tex); if (vao != 0) context.extensions.glDeleteVertexArrays(1, &vao); tex = vao = 0;
}
void Escena::renderOpenGL() {
    if (program == nullptr) return;
    Frame f; int w, h; bool fresh = false;
    { const ScopedLock l(lock); f = next; w = width; h = height; if (nextLetters.fresh) { std::swap(letters, nextLetters); letters.fresh = true; nextLetters = {}; fresh = true; } }
    if (letters.w == 0) return;
    auto& x = context.extensions; const double s = context.getRenderingScale(); w = jmax(1, roundToInt(w * s)); h = jmax(1, roundToInt(h * s));
    x.glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    if (fresh) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, letters.w, letters.h, 0, GL_RED, GL_UNSIGNED_BYTE, letters.px.data()); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLint) GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (GLint) GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint) GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint) GL_CLAMP_TO_EDGE);
    }
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST);
    // Cada tanto mide cuánto tarda la placa de video y ajusta la resolución de la ilustración; el texto no cambia.
    const bool measure = fixedQuality <= 0 && ++count % 24 == 8; if (fixedQuality > 0) quality = fixedQuality;
    if (measure) glFinish(); const double t0 = Time::getMillisecondCounterHiRes();
    const int rw = jmax(1, roundToInt((float) w * quality)), rh = jmax(1, roundToInt((float) h * quality)); bool direct = quality > .99f;
    if (!direct && (buffer.getWidth() != rw || buffer.getHeight() != rh)) direct = !buffer.initialise(context, rw, rh);
    if (direct) draw(w, h, f);
    else {
        buffer.makeCurrentRenderingTarget(); draw(rw, rh, f); buffer.releaseAsRenderingTarget();
        x.glBindFramebuffer(GL_READ_FRAMEBUFFER, buffer.getFrameBufferID()); x.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, context.getFrameBufferID()); glBlitFramebuffer(0, 0, rw, rh, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_LINEAR); x.glBindFramebuffer(GL_FRAMEBUFFER, context.getFrameBufferID());
    }
    if (measure) { glFinish(); const double ms = Time::getMillisecondCounterHiRes() - t0; if (ms > 8 && quality > .4f) quality = jmax(.4f, quality * (ms > 20 ? .6f : .8f)); else if (ms < 3 && quality < 1) quality = jmin(1.f, quality * 1.25f); }
    glViewport(0, 0, w, h);
}
void Escena::draw(int w, int h, const Frame& f) {
    glViewport(0, 0, w, h); auto& p = *program; p.use(); const float z = letters.z;
    context.extensions.glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    p.setUniform("W", 0); p.setUniform("R", (float) w, (float) h); p.setUniform("C", letters.cx, letters.cy); p.setUniform("V", (float) h * kStage); p.setUniform("Z", z); p.setUniform("FL", letters.cy - .87f);
    p.setUniform("T", f.time); p.setUniform("F", f.foco); p.setUniform("A", f.aire); p.setUniform("CF", f.cf); p.setUniform("CA", f.ca); p.setUniform("D", f.duck); p.setUniform("ON", 1.f); p.setUniform("P", f.guard); p.setUniform("H", f.level.data(), 64);
    auto& x = context.extensions; x.glBindVertexArray(vao); glDrawArrays(GL_TRIANGLES, 0, 3); x.glBindVertexArray(0); x.glUseProgram(0); glBindTexture(GL_TEXTURE_2D, 0);
}
