#pragma once

#ifdef __ANDROID__
#ifndef VK_USE_PLATFORM_ANDROID_KHR
#define VK_USE_PLATFORM_ANDROID_KHR
#endif
#include <vulkan/vulkan.h>
#include "android_glfw_compat.h"
struct android_app;
#else
#include <GLFW/glfw3.h>
#endif

#include <memory>

inline constexpr float LOGICAL_WIDTH = 1366.f;
inline constexpr float LOGICAL_HEIGHT = 768.f;

struct Color {
    float r, g, b, a;
};

enum class SurfaceMaterial {
    PlayerArmor,
    CreatureHide,
    Stone,
    Metal,
    Ice,
    Energy,
    Water,
    Lava
};

class Renderer {
public:
    GLFWwindow* win = nullptr;

    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void init();
#ifdef __ANDROID__
    void init(android_app* app);
#endif
    bool beginFrame();
    void endFrame(Color clear);
    void quad(float x, float y, float w, float h, Color top, Color bot);
    void materialQuad(float x, float y, float w, float h, Color top, Color bot,
                      SurfaceMaterial material);
    void background(Color top, Color bot, float time);
    void setShadersEnabled(bool enabled);
    void setDayNight(float daylight);
    void setAmbientLighting(float daylight);
    void setPlayerLight(float x, float y, float strength);
    void setScreenTransform(float offsetX, float offsetY, float zoom, float rotation);
    void rect(float x, float y, float w, float h, Color c);
    void materialRect(float x, float y, float w, float h, Color color,
                      SurfaceMaterial material);
    void cleanup();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
