#include "game.h"
#include "renderer.h"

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
    const auto frameInterval = std::chrono::duration<double>(1.0 / 60.0);
    auto nextFrame = Clock::now();
    double last = glfwGetTime(), acc = 0, titleT = 0;
    while (!glfwWindowShouldClose(R.win)) {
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
