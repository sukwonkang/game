#pragma once

#include <GLFW/glfw3.h>

#include <memory>

inline constexpr float LOGICAL_WIDTH = 1366.f;
inline constexpr float LOGICAL_HEIGHT = 768.f;

struct Color {
    float r, g, b, a;
};

class Renderer {
public:
    GLFWwindow* win = nullptr;

    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void init();
    bool beginFrame();
    void endFrame(Color clear);
    void quad(float x, float y, float w, float h, Color top, Color bot);
    void background(Color top, Color bot, float time);
    void setShadersEnabled(bool enabled);
    void rect(float x, float y, float w, float h, Color c);
    void cleanup();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
