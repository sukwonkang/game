#include "game_impl.h"

Game::Game() : impl(std::make_unique<Impl>()) {}
Game::~Game() = default;

void Game::init(GLFWwindow* window) { impl->init(window); }
void Game::input() { impl->input(); }
void Game::step(float dt) { impl->step(dt); }
Color Game::clearColor() const { return impl->clearColor(); }
int Game::frameLimit() const { return impl->frameLimit(); }
void Game::updateTitle() { impl->updateTitle(); }
void Game::draw(Renderer& renderer) { impl->draw(renderer); }
