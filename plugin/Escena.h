#pragma once
#include <juce_opengl/juce_opengl.h>

// La ilustración: el cristal, los dos abanicos de luz, las letras y el piso que los refleja.
class Escena : public juce::OpenGLRenderer {
public:
    struct Frame { float time = 0, foco = 0, aire = 0, cf = 1, ca = 0, duck = 0, guard = 0; std::array<float, 64> level {}; };
    juce::OpenGLContext context; std::atomic<bool> ready { false };
    float fixedQuality = 0; // >0: no adaptar la resolución (capturas)
    static constexpr float kStage = .78f; // alto de la escena; lo que queda debajo es el piso

    void setSize(int w, int h, float scale); // hilo de la interfaz: dibuja las letras a medida
    void setFrame(const Frame& f) { const juce::ScopedLock l(lock); next = f; }
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
private:
    void draw(int w, int h, const Frame&);
    struct Letters { std::vector<juce::uint8> px; int w = 0, h = 0; float z = 1, cx = 0, cy = .03f; bool fresh = false; };
    juce::CriticalSection lock; Frame next; Letters nextLetters, letters; int width = 1, height = 1;
    std::unique_ptr<juce::OpenGLShaderProgram> program; juce::OpenGLFrameBuffer buffer; GLuint tex = 0, vao = 0; float quality = 1; int count = 0;
};
