#include "android_glfw_compat.h"

#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iterator>

namespace {

constexpr float LOGICAL_WIDTH = 1366.f;
constexpr float LOGICAL_HEIGHT = 768.f;
GLFWwindow* activeWindow = nullptr;

bool pointerToLogical(GLFWwindow* window, std::size_t pointerIndex, float& x, float& y) {
    if (!window || pointerIndex >= window->touches.size() || !window->touches[pointerIndex])
        return false;
    const int width = window->app && window->app->window
        ? ANativeWindow_getWidth(window->app->window) : 0;
    const int height = window->app && window->app->window
        ? ANativeWindow_getHeight(window->app->window) : 0;
    if (width <= 0 || height <= 0) return false;

    const float scale = std::min(width / LOGICAL_WIDTH, height / LOGICAL_HEIGHT);
    const float offsetX = (width - LOGICAL_WIDTH * scale) * 0.5f;
    const float offsetY = (height - LOGICAL_HEIGHT * scale) * 0.5f;
    x = (window->touchX[pointerIndex] - offsetX) / scale;
    y = (window->touchY[pointerIndex] - offsetY) / scale;
    return true;
}

bool isTouchControl(GLFWwindow* window, std::size_t pointerIndex) {
    float x = 0.f, y = 0.f;
    if (!pointerToLogical(window, pointerIndex, x, y)) return false;
    if (y >= LOGICAL_HEIGHT - 150.f && x < 280.f) return true;
    if (y >= LOGICAL_HEIGHT - 280.f && y < LOGICAL_HEIGHT - 145.f && x < 280.f) return true;
    if (y >= LOGICAL_HEIGHT - 165.f && x > LOGICAL_WIDTH - 175.f) return true;
    if (y >= LOGICAL_HEIGHT - 280.f && y < LOGICAL_HEIGHT - 155.f &&
        x > LOGICAL_WIDTH - 300.f && x <= LOGICAL_WIDTH - 165.f) return true;
    return y >= LOGICAL_HEIGHT - ANDROID_ACTION_ROW_BOTTOM_OFFSET - ANDROID_ACTION_ROW_HEIGHT &&
           y < LOGICAL_HEIGHT - ANDROID_ACTION_ROW_BOTTOM_OFFSET &&
           x >= ANDROID_ACTION_ROW_X &&
           x < ANDROID_ACTION_ROW_X + ANDROID_ACTION_BUTTON_STEP * 10.f;
}

bool touchMapsKey(GLFWwindow* window, std::size_t pointerIndex, int key) {
    float x = 0.f, y = 0.f;
    if (!pointerToLogical(window, pointerIndex, x, y)) return false;

    if (y >= LOGICAL_HEIGHT - 150.f && x < 280.f)
        return key == (x < 140.f ? GLFW_KEY_LEFT : GLFW_KEY_RIGHT);
    if (y >= LOGICAL_HEIGHT - 280.f && y < LOGICAL_HEIGHT - 145.f && x < 280.f)
        return key == GLFW_KEY_DOWN || key == GLFW_KEY_S;
    if (y >= LOGICAL_HEIGHT - 165.f && x > LOGICAL_WIDTH - 175.f)
        return key == GLFW_KEY_SPACE || key == GLFW_KEY_UP || key == GLFW_KEY_W;
    if (y >= LOGICAL_HEIGHT - 280.f && y < LOGICAL_HEIGHT - 155.f &&
        x > LOGICAL_WIDTH - 300.f && x <= LOGICAL_WIDTH - 165.f)
        return key == GLFW_KEY_R;

    if (y < LOGICAL_HEIGHT - ANDROID_ACTION_ROW_BOTTOM_OFFSET - ANDROID_ACTION_ROW_HEIGHT ||
        y >= LOGICAL_HEIGHT - ANDROID_ACTION_ROW_BOTTOM_OFFSET ||
        x < ANDROID_ACTION_ROW_X ||
        x >= ANDROID_ACTION_ROW_X + ANDROID_ACTION_BUTTON_STEP * 10.f)
        return false;
    static constexpr int actionKeys[] = {
        GLFW_KEY_C, GLFW_KEY_F, GLFW_KEY_G, GLFW_KEY_B, GLFW_KEY_T,
        GLFW_KEY_H, GLFW_KEY_V, GLFW_KEY_Y, GLFW_KEY_X, GLFW_KEY_Z
    };
    const int index = static_cast<int>((x - ANDROID_ACTION_ROW_X) /
                                       ANDROID_ACTION_BUTTON_STEP);
    return index >= 0 && index < static_cast<int>(std::size(actionKeys)) &&
           key == actionKeys[index];
}

int glfwKeyFromAndroid(int keyCode) {
    switch (keyCode) {
        case AKEYCODE_ESCAPE:
        case AKEYCODE_BACK: return GLFW_KEY_ESCAPE;
        case AKEYCODE_ENTER:
        case AKEYCODE_DPAD_CENTER: return GLFW_KEY_ENTER;
        case AKEYCODE_SPACE: return GLFW_KEY_SPACE;
        case AKEYCODE_DPAD_LEFT: return GLFW_KEY_LEFT;
        case AKEYCODE_DPAD_RIGHT: return GLFW_KEY_RIGHT;
        case AKEYCODE_DPAD_DOWN: return GLFW_KEY_DOWN;
        case AKEYCODE_DPAD_UP: return GLFW_KEY_UP;
        case AKEYCODE_MINUS: return '-';
        case AKEYCODE_EQUALS: return '=';
        case AKEYCODE_0: return GLFW_KEY_0;
        case AKEYCODE_1: return GLFW_KEY_0 + 1;
        case AKEYCODE_2: return GLFW_KEY_0 + 2;
        case AKEYCODE_3: return GLFW_KEY_0 + 3;
        case AKEYCODE_4: return GLFW_KEY_0 + 4;
        case AKEYCODE_5: return GLFW_KEY_0 + 5;
        case AKEYCODE_6: return GLFW_KEY_0 + 6;
        case AKEYCODE_7: return GLFW_KEY_0 + 7;
        case AKEYCODE_8: return GLFW_KEY_0 + 8;
        case AKEYCODE_9: return GLFW_KEY_0 + 9;
        case AKEYCODE_A: return GLFW_KEY_A;
        case AKEYCODE_B: return GLFW_KEY_B;
        case AKEYCODE_C: return GLFW_KEY_C;
        case AKEYCODE_D: return GLFW_KEY_D;
        case AKEYCODE_F: return GLFW_KEY_F;
        case AKEYCODE_G: return GLFW_KEY_G;
        case AKEYCODE_H: return GLFW_KEY_H;
        case AKEYCODE_R: return GLFW_KEY_R;
        case AKEYCODE_S: return GLFW_KEY_S;
        case AKEYCODE_T: return GLFW_KEY_T;
        case AKEYCODE_V: return GLFW_KEY_V;
        case AKEYCODE_W: return GLFW_KEY_W;
        case AKEYCODE_X: return GLFW_KEY_X;
        case AKEYCODE_Y: return GLFW_KEY_Y;
        case AKEYCODE_Z: return GLFW_KEY_Z;
        default: return -1;
    }
}

void handleTouch(GLFWwindow* window, AInputEvent* event) {
    const int action = AMotionEvent_getAction(event);
    const int actionMasked = action & AMOTION_EVENT_ACTION_MASK;
    const std::size_t actionIndex =
        static_cast<std::size_t>((action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
                                 AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
    const std::size_t pointerCount = std::min<std::size_t>(
        AMotionEvent_getPointerCount(event), window->touches.size());

    for (std::size_t i = 0; i < pointerCount; ++i) {
        const int pointerId = AMotionEvent_getPointerId(event, i);
        if (pointerId < 0) continue;
        auto found = std::find(window->touchIds.begin(), window->touchIds.end(), pointerId);
        std::size_t slot = static_cast<std::size_t>(found - window->touchIds.begin());
        const bool pointerDown = (actionMasked == AMOTION_EVENT_ACTION_DOWN ||
                                  actionMasked == AMOTION_EVENT_ACTION_POINTER_DOWN) &&
                                 i == actionIndex;
        if (found == window->touchIds.end() && pointerDown) {
            found = std::find(window->touchIds.begin(), window->touchIds.end(), -1);
            if (found == window->touchIds.end()) continue;
            slot = static_cast<std::size_t>(found - window->touchIds.begin());
            window->touchIds[slot] = pointerId;
            window->touches[slot] = true;
        }
        if (slot >= window->touches.size() || window->touchIds[slot] != pointerId)
            continue;
        window->touchX[slot] = AMotionEvent_getX(event, i);
        window->touchY[slot] = AMotionEvent_getY(event, i);
        window->lastCursorX = window->touchX[slot];
        window->lastCursorY = window->touchY[slot];
        if (pointerDown) {
            for (std::size_t key = 0; key < window->pressedKeys.size(); ++key)
                if (touchMapsKey(window, slot, static_cast<int>(key)))
                    window->pressedKeys[key] = true;
            if (!isTouchControl(window, slot))
                window->mouseClickPulse = true;
        }
        if ((actionMasked == AMOTION_EVENT_ACTION_UP ||
             actionMasked == AMOTION_EVENT_ACTION_POINTER_UP) && i == actionIndex) {
            window->touches[slot] = false;
            window->touchIds[slot] = -1;
        }
    }
    if (actionMasked == AMOTION_EVENT_ACTION_CANCEL) {
        window->touches.fill(false);
        window->touchIds.fill(-1);
    }
}

} // namespace

extern "C" int androidPlatformInput(android_app* app, AInputEvent* event) {
    if (!app || !app->userData || !event) return 0;
    auto* window = static_cast<GLFWwindow*>(app->userData);
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY) {
        const int key = glfwKeyFromAndroid(AKeyEvent_getKeyCode(event));
        if (key < 0 || key >= static_cast<int>(window->keys.size())) return 0;
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN)
            window->keys[static_cast<std::size_t>(key)] = true;
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN)
            window->pressedKeys[static_cast<std::size_t>(key)] = true;
        else if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_UP)
            window->keys[static_cast<std::size_t>(key)] = false;
        return 1;
    }
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        handleTouch(window, event);
        return 1;
    }
    return 0;
}

int glfwGetKey(GLFWwindow* window, int key) {
    if (!window || key < 0 || key >= static_cast<int>(window->keys.size()))
        return GLFW_RELEASE;
    if (window->keys[static_cast<std::size_t>(key)] ||
        window->pressedKeys[static_cast<std::size_t>(key)]) return GLFW_PRESS;
    for (std::size_t i = 0; i < window->touches.size(); ++i)
        if (touchMapsKey(window, i, key)) return GLFW_PRESS;
    return GLFW_RELEASE;
}

int glfwGetMouseButton(GLFWwindow* window, int button) {
    if (!window || button != GLFW_MOUSE_BUTTON_LEFT) return GLFW_RELEASE;
    if (window->mouseClickPulse) return GLFW_PRESS;
    for (std::size_t i = 0; i < window->touches.size(); ++i)
        if (window->touches[i] && !isTouchControl(window, i)) return GLFW_PRESS;
    return GLFW_RELEASE;
}

void glfwGetCursorPos(GLFWwindow* window, double* x, double* y) {
    if (x) *x = 0.0;
    if (y) *y = 0.0;
    if (!window) return;
    bool foundTouch = false;
    for (std::size_t i = 0; i < window->touches.size(); ++i) {
        if (!window->touches[i]) continue;
        if (x) *x = window->touchX[i];
        if (y) *y = window->touchY[i];
        foundTouch = true;
        break;
    }
    if (!foundTouch) {
        if (x) *x = window->lastCursorX;
        if (y) *y = window->lastCursorY;
    }
}

void glfwGetWindowSize(GLFWwindow* window, int* width, int* height) {
    const int w = window && window->app && window->app->window
        ? ANativeWindow_getWidth(window->app->window) : 0;
    const int h = window && window->app && window->app->window
        ? ANativeWindow_getHeight(window->app->window) : 0;
    if (width) *width = w;
    if (height) *height = h;
}

void glfwGetWindowPos(GLFWwindow*, int* x, int* y) {
    if (x) *x = 0;
    if (y) *y = 0;
}

void glfwGetFramebufferSize(GLFWwindow* window, int* width, int* height) {
    glfwGetWindowSize(window, width, height);
}

int glfwWindowShouldClose(GLFWwindow* window) {
    return !window || window->shouldClose ? GLFW_TRUE : GLFW_FALSE;
}

void glfwSetWindowShouldClose(GLFWwindow* window, int value) {
    if (window) window->shouldClose = value == GLFW_TRUE;
}

void glfwSetWindowTitle(GLFWwindow*, const char*) {}

void glfwPollEvents() {
    androidPlatformPollEvents(activeWindow, 0);
}

void glfwWaitEvents() {
    androidPlatformPollEvents(activeWindow, 100);
}

double glfwGetTime() {
    using Clock = std::chrono::steady_clock;
    static const auto start = Clock::now();
    return std::chrono::duration<double>(Clock::now() - start).count();
}

void glfwDestroyWindow(GLFWwindow*) {}
void glfwTerminate() {}

void androidPlatformSetWindow(GLFWwindow* window) {
    activeWindow = window;
    if (window)
        window->touchIds.fill(-1);
}

void androidPlatformResetInput(GLFWwindow* window) {
    if (!window) return;
    window->keys.fill(false);
    window->pressedKeys.fill(false);
    window->touches.fill(false);
    window->touchIds.fill(-1);
    window->mouseClickPulse = false;
}

void androidPlatformEndFrameInput(GLFWwindow* window) {
    if (!window) return;
    window->pressedKeys.fill(false);
    window->mouseClickPulse = false;
}

void androidPlatformPollEvents(GLFWwindow* window, int timeoutMilliseconds) {
    if (!window) return;
    androidPlatformPollAppEvents(window->app, timeoutMilliseconds);
}

void androidPlatformPollAppEvents(android_app* app, int timeoutMilliseconds) {
    if (!app) return;
    int events = 0;
    void* data = nullptr;
    int identifier = 0;
    while ((identifier = ALooper_pollOnce(timeoutMilliseconds, nullptr, &events, &data)) >= 0) {
        auto* source = static_cast<android_poll_source*>(data);
        if (source) source->process(app, source);
        if (app->destroyRequested) break;
        timeoutMilliseconds = 0;
        data = nullptr;
    }
}
