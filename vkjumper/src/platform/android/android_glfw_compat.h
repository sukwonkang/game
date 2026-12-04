#pragma once

#include <android/input.h>

#include <array>

struct android_app;

inline constexpr float ANDROID_ACTION_ROW_X = 288.f;
inline constexpr float ANDROID_ACTION_BUTTON_STEP = 58.f;
inline constexpr float ANDROID_ACTION_BUTTON_WIDTH = 52.f;
inline constexpr float ANDROID_ACTION_ROW_BOTTOM_OFFSET = 20.f;
inline constexpr float ANDROID_ACTION_ROW_HEIGHT = 78.f;

struct GLFWwindow {
    android_app* app = nullptr;
    std::array<bool, 512> keys{};
    std::array<bool, 512> pressedKeys{};
    std::array<bool, 10> touches{};
    std::array<int, 10> touchIds{};
    std::array<float, 10> touchX{};
    std::array<float, 10> touchY{};
    float lastCursorX = 0.f;
    float lastCursorY = 0.f;
    bool mouseClickPulse = false;
    bool shouldClose = false;
};

inline constexpr int GLFW_FALSE = 0;
inline constexpr int GLFW_TRUE = 1;
inline constexpr int GLFW_PRESS = 1;
inline constexpr int GLFW_RELEASE = 0;
inline constexpr int GLFW_MOUSE_BUTTON_LEFT = 0;
inline constexpr int GLFW_KEY_SPACE = 32;
inline constexpr int GLFW_KEY_0 = 48;
inline constexpr int GLFW_KEY_9 = 57;
inline constexpr int GLFW_KEY_MINUS = 45;
inline constexpr int GLFW_KEY_EQUAL = 61;
inline constexpr int GLFW_KEY_A = 65;
inline constexpr int GLFW_KEY_B = 66;
inline constexpr int GLFW_KEY_C = 67;
inline constexpr int GLFW_KEY_D = 68;
inline constexpr int GLFW_KEY_F = 70;
inline constexpr int GLFW_KEY_G = 71;
inline constexpr int GLFW_KEY_H = 72;
inline constexpr int GLFW_KEY_R = 82;
inline constexpr int GLFW_KEY_S = 83;
inline constexpr int GLFW_KEY_T = 84;
inline constexpr int GLFW_KEY_V = 86;
inline constexpr int GLFW_KEY_W = 87;
inline constexpr int GLFW_KEY_X = 88;
inline constexpr int GLFW_KEY_Y = 89;
inline constexpr int GLFW_KEY_Z = 90;
inline constexpr int GLFW_KEY_ESCAPE = 256;
inline constexpr int GLFW_KEY_ENTER = 257;
inline constexpr int GLFW_KEY_KP_SUBTRACT = 333;
inline constexpr int GLFW_KEY_KP_ADD = 334;
inline constexpr int GLFW_KEY_KP_0 = 320;
inline constexpr int GLFW_KEY_LEFT = 263;
inline constexpr int GLFW_KEY_RIGHT = 262;
inline constexpr int GLFW_KEY_DOWN = 264;
inline constexpr int GLFW_KEY_UP = 265;

int glfwGetKey(GLFWwindow* window, int key);
int glfwGetMouseButton(GLFWwindow* window, int button);
void glfwGetCursorPos(GLFWwindow* window, double* x, double* y);
void glfwGetWindowSize(GLFWwindow* window, int* width, int* height);
void glfwGetWindowPos(GLFWwindow* window, int* x, int* y);
void glfwGetFramebufferSize(GLFWwindow* window, int* width, int* height);
int glfwWindowShouldClose(GLFWwindow* window);
void glfwSetWindowShouldClose(GLFWwindow* window, int value);
void glfwSetWindowTitle(GLFWwindow* window, const char* title);
void glfwPollEvents();
void glfwWaitEvents();
double glfwGetTime();
void glfwDestroyWindow(GLFWwindow* window);
void glfwTerminate();
void androidPlatformSetWindow(GLFWwindow* window);
void androidPlatformResetInput(GLFWwindow* window);
void androidPlatformEndFrameInput(GLFWwindow* window);
void androidPlatformPollEvents(GLFWwindow* window, int timeoutMilliseconds);
void androidPlatformPollAppEvents(android_app* app, int timeoutMilliseconds);
