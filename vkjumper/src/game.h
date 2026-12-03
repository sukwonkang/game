#pragma once

#include "renderer.h"

#include <memory>

class Game {
public:
    Game();
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void init(GLFWwindow* window);
    void input();
    void step(float dt);
    Color clearColor() const;
    int frameLimit() const;
    void updateTitle();
    void draw(Renderer& renderer);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
