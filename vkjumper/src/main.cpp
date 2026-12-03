#include "game.h"
#include "renderer.h"

#ifdef __ANDROID__
#include <android_native_app_glue.h>

#include "android_glfw_compat.h"

#include <algorithm>
#include <chrono>
#include <thread>

extern "C" int androidPlatformInput(android_app* app, AInputEvent* event);
void androidPlatformResetInput(GLFWwindow* window);

namespace {

bool androidPaused = false;

void handleAppCommand(android_app* app, int32_t command) {
    if (command == APP_CMD_PAUSE) {
        androidPaused = true;
        androidPlatformResetInput(static_cast<GLFWwindow*>(app->userData));
    }
    if (command == APP_CMD_RESUME) androidPaused = false;
}

} // namespace

extern "C" void android_main(android_app* app) {
    app_dummy();
    app->onAppCmd = handleAppCommand;
    app->onInputEvent = androidPlatformInput;

    Renderer renderer;
    Game game;
    bool rendererReady = false;
    bool gameReady = false;

    using Clock = std::chrono::steady_clock;
    constexpr float STEP = 1.f / 120.f;
    int activeFrameLimit = 500;
    auto nextFrame = Clock::now();
    double last = glfwGetTime(), accumulator = 0.0, titleTimer = 0.0;

    while (!app->destroyRequested) {
        if (!app->window) {
            if (rendererReady) {
                renderer.cleanup();
                rendererReady = false;
            }
            androidPlatformPollAppEvents(app, -1);
            continue;
        }

        if (!rendererReady) {
            renderer.init(app);
            app->userData = renderer.win;
            androidPlatformSetWindow(renderer.win);
            if (!gameReady) {
                game.init(renderer.win);
                gameReady = true;
            }
            last = glfwGetTime();
            nextFrame = Clock::now();
            rendererReady = true;
        }

        if (androidPaused) {
            androidPlatformPollEvents(renderer.win, 100);
            last = glfwGetTime();
            nextFrame = Clock::now();
            continue;
        }

        const int requestedFrameLimit = game.frameLimit();
        if (requestedFrameLimit != activeFrameLimit) {
            activeFrameLimit = requestedFrameLimit;
            nextFrame = Clock::now();
        }
        const auto frameInterval = std::chrono::duration<double>(1.0 / activeFrameLimit);
        const auto frameStart = Clock::now();
        if (frameStart < nextFrame) std::this_thread::sleep_until(nextFrame);
        else nextFrame = frameStart;
        nextFrame += std::chrono::duration_cast<Clock::duration>(frameInterval);

        glfwPollEvents();
        if (!app->window) {
            renderer.cleanup();
            rendererReady = false;
            last = glfwGetTime();
            continue;
        }
        if (androidPaused) {
            last = glfwGetTime();
            nextFrame = Clock::now();
            continue;
        }
        const double now = glfwGetTime();
        accumulator += std::min(now - last, 0.1);
        last = now;
        game.input();
        androidPlatformEndFrameInput(renderer.win);
        while (accumulator >= STEP) {
            game.step(STEP);
            accumulator -= STEP;
        }
        if (now - titleTimer > 0.2) {
            game.updateTitle();
            titleTimer = now;
        }
        if (renderer.beginFrame()) {
            game.draw(renderer);
            renderer.endFrame(game.clearColor());
        }
        const auto frameEnd = Clock::now();
        if (frameEnd > nextFrame) nextFrame = frameEnd;
    }

    if (rendererReady) renderer.cleanup();
}

#else

#include <algorithm>
#include <chrono>
#include <thread>

int main() {
    Renderer R;
    R.init();
    Game game;
    game.init(R.win);

    using Clock = std::chrono::steady_clock;
    const float STEP = 1.f / 120.f;
    int activeFrameLimit = game.frameLimit();
    auto nextFrame = Clock::now();
    double last = glfwGetTime(), acc = 0, titleT = 0;
    while (!glfwWindowShouldClose(R.win)) {
        const int requestedFrameLimit = game.frameLimit();
        if (requestedFrameLimit != activeFrameLimit) {
            activeFrameLimit = requestedFrameLimit;
            nextFrame = Clock::now();
        }
        const auto frameInterval = std::chrono::duration<double>(1.0 / activeFrameLimit);
        const auto frameStart = Clock::now();
        if (frameStart < nextFrame) std::this_thread::sleep_until(nextFrame);
        else nextFrame = frameStart;
        nextFrame += std::chrono::duration_cast<Clock::duration>(frameInterval);

        glfwPollEvents();
        double now = glfwGetTime();
        acc += std::min(now - last, 0.1);
        last = now;
        game.input();
        while (acc >= STEP) { game.step(STEP); acc -= STEP; }
        if (now - titleT > 0.2) { game.updateTitle(); titleT = now; }
        if (R.beginFrame()) {
            game.draw(R);
            R.endFrame(game.clearColor());
        }
        const auto frameEnd = Clock::now();
        if (frameEnd > nextFrame) nextFrame = frameEnd;
    }
    R.cleanup();
    return 0;
}

#endif
