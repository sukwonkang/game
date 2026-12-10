#include "game_impl.h"

void Game::Impl::init(GLFWwindow* w) {
    win = w;
    initDisplaySettings();
    loadUserOptions();
    audio.init();
    newGame();
    if (!SHOW_PREQUEL) openingMessageTimer = 7.f;
}

void Game::Impl::input() {
    auto K = [&](int k) { return glfwGetKey(win, k) == GLFW_PRESS; };
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
        const bool held = K(key);
        rawKeyPressed[static_cast<std::size_t>(key)] =
            held && !rawKeyHeld[static_cast<std::size_t>(key)];
        rawKeyHeld[static_cast<std::size_t>(key)] = held;
    }
    if (controlsMenuOpen) {
        double cursorX = 0, cursorY = 0;
        glfwGetCursorPos(win, &cursorX, &cursorY);
        int windowW = 0, windowH = 0;
        glfwGetWindowSize(win, &windowW, &windowH);
        if (windowW > 0 && windowH > 0) {
            const float scale = std::min(windowW / W, windowH / H);
            const float offsetX = (windowW - W * scale) * 0.5f;
            const float offsetY = (windowH - H * scale) * 0.5f;
            selectionCursorX = (static_cast<float>(cursorX) - offsetX) / scale;
            selectionCursorY = (static_cast<float>(cursorY) - offsetY) / scale;
        }
        const bool click = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (click && !selectionClickHeld) {
            const int row = controlsRowAtCursor();
            if (row >= 0) {
                controlsSelection = row;
                waitingForBinding = true;
                bindingRejected = false;
            } else if (selectionCursorX >= W * 0.5f - 350.f &&
                       selectionCursorX <= W * 0.5f + 350.f &&
                       selectionCursorY >= 620.f) {
                if (waitingForBinding) {
                    waitingForBinding = false;
                    bindingRejected = false;
                } else {
                    controlsMenuOpen = false;
                }
            }
        }
        selectionClickHeld = click;
        updateControlsMenuInput();
        return;
    }

    const std::size_t leftAction = static_cast<std::size_t>(KeyAction::LEFT);
    const std::size_t rightAction = static_cast<std::size_t>(KeyAction::RIGHT);
    const std::size_t jumpAction = static_cast<std::size_t>(KeyAction::JUMP);
    const std::size_t dropAction = static_cast<std::size_t>(KeyAction::DROP);
    left = K(boundKey(KeyAction::LEFT)) ||
           (boundKey(KeyAction::LEFT) == DEFAULT_KEY_BINDINGS[leftAction] &&
            K(GLFW_KEY_LEFT) && !keyAlreadyBound(GLFW_KEY_LEFT, leftAction));
    right = K(boundKey(KeyAction::RIGHT)) ||
            (boundKey(KeyAction::RIGHT) == DEFAULT_KEY_BINDINGS[rightAction] &&
             K(GLFW_KEY_RIGHT) && !keyAlreadyBound(GLFW_KEY_RIGHT, rightAction));
    const bool alternateJump =
        (K(GLFW_KEY_W) && !keyAlreadyBound(GLFW_KEY_W, jumpAction)) ||
        (K(GLFW_KEY_UP) && !keyAlreadyBound(GLFW_KEY_UP, jumpAction));
    bool j = K(boundKey(KeyAction::JUMP)) ||
             (boundKey(KeyAction::JUMP) == DEFAULT_KEY_BINDINGS[jumpAction] && alternateJump);
    bool d = K(boundKey(KeyAction::DROP)) ||
             (boundKey(KeyAction::DROP) == DEFAULT_KEY_BINDINGS[dropAction] &&
              K(GLFW_KEY_DOWN) && !keyAlreadyBound(GLFW_KEY_DOWN, dropAction));
    bool r = K(boundKey(KeyAction::SABER)), e = K(GLFW_KEY_ENTER);
    bool c = K(boundKey(KeyAction::CAR)), f = K(boundKey(KeyAction::FIRE));
    bool x = K(boundKey(KeyAction::FLAME)), g = K(boundKey(KeyAction::NET));
    bool b = K(boundKey(KeyAction::CATAPULT)), h = K(boundKey(KeyAction::PULL));
    bool v = K(boundKey(KeyAction::BRIDGE)), y = K(boundKey(KeyAction::ROCKET));
    bool t = K(boundKey(KeyAction::PLATFORM)), z = K(boundKey(KeyAction::SLOW));
    bool esc = K(GLFW_KEY_ESCAPE);
    bool volumeDown = K(GLFW_KEY_MINUS) || K(GLFW_KEY_KP_SUBTRACT);
    bool volumeUp = K(GLFW_KEY_EQUAL) || K(GLFW_KEY_KP_ADD);
    int numberKeys = 0;
    for (int digit = 0; digit <= 9; digit++)
        if (K(GLFW_KEY_0 + digit) || K(GLFW_KEY_KP_0 + digit))
            numberKeys |= 1 << digit;
    const int newlyPressedNumbers = numberKeys & ~numberKeysHeld;
    if (newlyPressedNumbers) {
        for (int digit = 0; digit <= 9; digit++) {
            if (newlyPressedNumbers & (1 << digit)) {
                levelCheatEdge = digit == 0 ? 10 : digit;
                break;
            }
        }
    }
    numberKeysHeld = numberKeys;
    bool click = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    double cursorX = 0, cursorY = 0;
    glfwGetCursorPos(win, &cursorX, &cursorY);
    int windowW = 0, windowH = 0;
    glfwGetWindowSize(win, &windowW, &windowH);
    if (windowW > 0 && windowH > 0) {
        float scale = std::min(windowW / W, windowH / H);
        float offsetX = (windowW - W * scale) * 0.5f;
        float offsetY = (windowH - H * scale) * 0.5f;
        selectionCursorX = (static_cast<float>(cursorX) - offsetX) / scale;
        selectionCursorY = (static_cast<float>(cursorY) - offsetY) / scale;
    }
    if (click && !selectionClickHeld && !platformSelectMode && !showPrologue &&
        selectionCursorX >= SHADER_BUTTON_X && selectionCursorX <= SHADER_BUTTON_X + SHADER_BUTTON_W &&
        selectionCursorY >= SHADER_BUTTON_Y && selectionCursorY <= SHADER_BUTTON_Y + SHADER_BUTTON_H)
        shadersEnabled = !shadersEnabled;
    if (click && !platformSelectMode &&
        selectionCursorX >= VOLUME_SLIDER_X - 4.f && selectionCursorX <= VOLUME_SLIDER_X + VOLUME_SLIDER_W + 4.f &&
        selectionCursorY >= 44.f && selectionCursorY <= 72.f) {
        audio.setVolume((selectionCursorX - VOLUME_SLIDER_X) / VOLUME_SLIDER_W);
    }
    if (j && !jumpHeld) jumpEdge = true;
    if (d && !downHeld) downEdge = true;
    if (r && !rHeld) rEdge = true;
    if (e && !enterHeld) enterEdge = true;
    if (c && !carHeld) carEdge = true;
    if (f && !fireHeld) fireEdge = true;
    if (x && !flamethrowerHeld) flamethrowerEdge = true;
    if (g && !netHeld) netEdge = true;
    if (b && !catapultHeld) catapultEdge = true;
    if (h && !platformPullHeld) platformPullEdge = true;
    if (v && !bridgeHeld) bridgeEdge = true;
    if (y && !rocketHeld) rocketEdge = true;
    if (t && !transformHeld) transformEdge = true;
    if (z && !slowTimeHeld) slowTimeEdge = true;
    if (click && !selectionClickHeld) selectionClickEdge = true;
    if (esc && !escapeHeld) escapeEdge = true;
    if (volumeDown && !volumeDownHeld) volumeDownEdge = true;
    if (volumeUp && !volumeUpHeld) volumeUpEdge = true;
    jumpHeld = j; downHeld = d; rHeld = r; enterHeld = e; carHeld = c; fireHeld = f; flamethrowerHeld = x; netHeld = g; catapultHeld = b; platformPullHeld = h; bridgeHeld = v; rocketHeld = y; transformHeld = t; slowTimeHeld = z;
    volumeDownHeld = volumeDown; volumeUpHeld = volumeUp;
    selectionClickHeld = click; escapeHeld = esc;
    if (escapeEdge && !platformSelectMode) {
        settingsMenuOpen = !settingsMenuOpen;
        settingsUpHeld = settingsDownHeld = settingsLeftHeld = settingsRightHeld = false;
    }
    if (settingsMenuOpen) {
        handleSettingsMenuInput(K(GLFW_KEY_UP) || K(GLFW_KEY_W),
                                K(GLFW_KEY_DOWN) || K(GLFW_KEY_S),
                                K(GLFW_KEY_LEFT), K(GLFW_KEY_RIGHT), enterEdge,
                                selectionClickEdge);
        left = right = false;
        clearEdges();
        return;
    }
}

void Game::Impl::initDisplaySettings() {
#ifdef __ANDROID__
    int width = 0, height = 0;
    glfwGetWindowSize(win, &width, &height);
    if (width > 0 && height > 0)
        displayResolutions.push_back({width, height, 0});
    displayResolutionIndex = 0;
    fullscreen = true;
#else
    glfwGetWindowPos(win, &windowedX, &windowedY);
    glfwGetWindowSize(win, &windowedWidth, &windowedHeight);
    fullscreen = glfwGetWindowMonitor(win) != nullptr;

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    int modeCount = 0;
    const GLFWvidmode* modes = monitor ? glfwGetVideoModes(monitor, &modeCount) : nullptr;
    for (int i = 0; i < modeCount; ++i) {
        auto found = std::find_if(displayResolutions.begin(), displayResolutions.end(),
            [&](const ScreenResolution& resolution) {
                return resolution.width == modes[i].width && resolution.height == modes[i].height;
            });
        if (found == displayResolutions.end()) {
            displayResolutions.push_back({modes[i].width, modes[i].height, modes[i].refreshRate});
        } else {
            found->refreshRate = std::max(found->refreshRate, modes[i].refreshRate);
        }
    }

    int width = windowedWidth, height = windowedHeight;
    if (fullscreen && monitor) {
        const GLFWvidmode* currentMode = glfwGetVideoMode(monitor);
        if (currentMode) {
            width = currentMode->width;
            height = currentMode->height;
        }
    }
    if (std::none_of(displayResolutions.begin(), displayResolutions.end(),
            [&](const ScreenResolution& resolution) {
                return resolution.width == width && resolution.height == height;
            })) {
        displayResolutions.push_back({width, height, 0});
    }
    std::sort(displayResolutions.begin(), displayResolutions.end(),
        [](const ScreenResolution& a, const ScreenResolution& b) {
            return a.width == b.width ? a.height < b.height : a.width < b.width;
        });
    auto current = std::find_if(displayResolutions.begin(), displayResolutions.end(),
        [&](const ScreenResolution& resolution) {
            return resolution.width == width && resolution.height == height;
        });
    displayResolutionIndex = static_cast<std::size_t>(current - displayResolutions.begin());
#endif
}

bool Game::Impl::applyDisplayResolution() {
#ifdef __ANDROID__
    return !displayResolutions.empty();
#else
    if (displayResolutions.empty() || displayResolutionIndex >= displayResolutions.size())
        return false;
    const ScreenResolution resolution = displayResolutions[displayResolutionIndex];
    if (!fullscreen) {
        windowedWidth = resolution.width;
        windowedHeight = resolution.height;
        glfwSetWindowSize(win, resolution.width, resolution.height);
        return true;
    }

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    int modeCount = 0;
    const GLFWvidmode* modes = monitor ? glfwGetVideoModes(monitor, &modeCount) : nullptr;
    const GLFWvidmode* selectedMode = nullptr;
    for (int i = 0; i < modeCount; ++i) {
        if (modes[i].width == resolution.width && modes[i].height == resolution.height &&
            (!selectedMode || modes[i].refreshRate > selectedMode->refreshRate))
            selectedMode = &modes[i];
    }
    if (!monitor || !selectedMode) {
        std::fprintf(stderr, "Display settings: selected fullscreen resolution is unavailable.\n");
        return false;
    }
    int monitorX = 0, monitorY = 0;
    glfwGetMonitorPos(monitor, &monitorX, &monitorY);
    glfwSetWindowMonitor(win, monitor, monitorX, monitorY, resolution.width,
                         resolution.height, selectedMode->refreshRate);
    return true;
#endif
}

void Game::Impl::setFullscreen(bool enabled) {
#ifdef __ANDROID__
    fullscreen = true;
    (void)enabled;
#else
    if (fullscreen == enabled) return;
    if (enabled) {
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        if (!monitor) {
            std::fprintf(stderr, "Display settings: no primary monitor is available.\n");
            return;
        }
        if (displayResolutionIndex >= displayResolutions.size() ||
            displayResolutions[displayResolutionIndex].refreshRate <= 0) {
            const GLFWvidmode* mode = glfwGetVideoMode(monitor);
            if (mode) {
                auto native = std::find_if(displayResolutions.begin(), displayResolutions.end(),
                    [&](const ScreenResolution& resolution) {
                        return resolution.width == mode->width && resolution.height == mode->height;
                    });
                if (native != displayResolutions.end())
                    displayResolutionIndex = static_cast<std::size_t>(native - displayResolutions.begin());
            }
        }
        glfwGetWindowPos(win, &windowedX, &windowedY);
        glfwGetWindowSize(win, &windowedWidth, &windowedHeight);
        fullscreen = true;
        if (!applyDisplayResolution()) fullscreen = false;
    } else {
        fullscreen = false;
        if (displayResolutionIndex < displayResolutions.size()) {
            const ScreenResolution resolution = displayResolutions[displayResolutionIndex];
            windowedWidth = resolution.width;
            windowedHeight = resolution.height;
            glfwSetWindowMonitor(win, nullptr, windowedX, windowedY,
                                 windowedWidth, windowedHeight, GLFW_DONT_CARE);
        }
    }
#endif
}

int Game::Impl::settingsRowAtCursor() const {
    const float rowStride = SETTINGS_ROW_HEIGHT + SETTINGS_ROW_GAP;
    const float offsetY = selectionCursorY - SETTINGS_ROWS_Y;
    if (selectionCursorX < SETTINGS_PANEL_X || selectionCursorX > SETTINGS_PANEL_X + SETTINGS_PANEL_WIDTH ||
        offsetY < 0.f)
        return -1;
    const int row = static_cast<int>(offsetY / rowStride);
    if (row < 0 || row >= SETTINGS_ROW_COUNT ||
        offsetY - row * rowStride > SETTINGS_ROW_HEIGHT)
        return -1;
    return row;
}

int Game::Impl::controlsRowAtCursor() const {
    const float panelX = W * 0.5f - 350.f;
    const float panelY = 48.f;
    const float offsetY = selectionCursorY - (panelY + 70.f);
    if (selectionCursorX < panelX + 20.f || selectionCursorX > panelX + 680.f ||
        offsetY < 0.f)
        return -1;
    const int row = static_cast<int>(offsetY / 31.f);
    if (row < 0 || row >= static_cast<int>(KEY_ACTION_COUNT) ||
        offsetY - row * 31.f > 27.f)
        return -1;
    return row;
}

void Game::Impl::adjustSettingsSelection(int direction) {
    switch (settingsSelection) {
        case 0:
            setFullscreen(!fullscreen);
            break;
        case 1:
            if (!displayResolutions.empty()) {
                const int count = static_cast<int>(displayResolutions.size());
                displayResolutionIndex = static_cast<std::size_t>(
                    (static_cast<int>(displayResolutionIndex) + direction + count) % count);
                applyDisplayResolution();
            }
            break;
        case 2: {
            auto current = std::find(FRAME_LIMIT_CHOICES.begin(), FRAME_LIMIT_CHOICES.end(), settingsFrameLimit);
            int index = current == FRAME_LIMIT_CHOICES.end() ? 0 :
                static_cast<int>(current - FRAME_LIMIT_CHOICES.begin());
            const int count = static_cast<int>(FRAME_LIMIT_CHOICES.size());
            settingsFrameLimit = FRAME_LIMIT_CHOICES[
                static_cast<std::size_t>((index + direction + count) % count)];
            break;
        }
        case 3:
            shadersEnabled = !shadersEnabled;
            break;
        case 4:
            audio.setEnabled(!audio.enabled());
            break;
        case 5:
            audio.setVolume(audio.volume() + direction * 0.05f);
            break;
        case 6:
            languageTurkish = !languageTurkish;
            saveUserOptions();
            break;
        case 7:
            worldArtStyle = (worldArtStyle + direction + WORLD_ART_STYLE_COUNT) %
                            WORLD_ART_STYLE_COUNT;
            saveUserOptions();
            break;
        default:
            break;
    }
}

void Game::Impl::activateSettingsSelection() {
    if (settingsSelection <= 4) {
        adjustSettingsSelection(1);
    } else if (settingsSelection == 7) {
        adjustSettingsSelection(1);
    } else if (settingsSelection == 6) {
        languageTurkish = !languageTurkish;
        saveUserOptions();
    } else if (settingsSelection == 8) {
        controlsMenuOpen = true;
        controlsSelection = 0;
        waitingForBinding = false;
        bindingRejected = false;
    } else if (settingsSelection == 9) {
        settingsMenuOpen = false;
        settingsUpHeld = settingsDownHeld = settingsLeftHeld = settingsRightHeld = false;
    } else if (settingsSelection == 10) {
        glfwSetWindowShouldClose(win, GLFW_TRUE);
    }
}

void Game::Impl::handleSettingsMenuInput(bool up, bool down, bool left, bool right,
                                 bool enter, bool click) {
    if (up && !settingsUpHeld)
        settingsSelection = (settingsSelection + SETTINGS_ROW_COUNT - 1) % SETTINGS_ROW_COUNT;
    if (down && !settingsDownHeld)
        settingsSelection = (settingsSelection + 1) % SETTINGS_ROW_COUNT;
    settingsUpHeld = up;
    settingsDownHeld = down;

    const int hoveredRow = settingsRowAtCursor();
    if (hoveredRow >= 0) settingsSelection = hoveredRow;
    if (left && !settingsLeftHeld) adjustSettingsSelection(-1);
    if (right && !settingsRightHeld) adjustSettingsSelection(1);
    settingsLeftHeld = left;
    settingsRightHeld = right;

    if (click && hoveredRow >= 0) {
        if (settingsSelection == 5) {
            const float sliderX = SETTINGS_PANEL_X + 470.f;
            const float sliderWidth = 142.f;
            if (selectionCursorX >= sliderX - 8.f &&
                selectionCursorX <= sliderX + sliderWidth + 8.f)
                audio.setVolume((selectionCursorX - sliderX) / sliderWidth);
        } else {
            activateSettingsSelection();
        }
    } else if (enter) {
        activateSettingsSelection();
    }
}

void Game::Impl::updateScreenEffects(float dt) {
    hitStopTimer = std::max(0.f, hitStopTimer - dt);
    lightningTimer = std::max(0.f, lightningTimer - dt);
    if (lightningTimer <= 0.f) lightningStrength = 0.f;
    constexpr float shakeSpring = 145.f;
    constexpr float shakeDamping = 25.f;
    shakeVelocityX += (-shakeSpring * shakeX - shakeDamping * shakeVelocityX) * dt;
    shakeVelocityY += (-shakeSpring * shakeY - shakeDamping * shakeVelocityY) * dt;
    shakeX = std::clamp(shakeX + shakeVelocityX * dt, -22.f, 22.f);
    shakeY = std::clamp(shakeY + shakeVelocityY * dt, -18.f, 18.f);

    zoomVelocity += (-105.f * zoomPunch - 23.f * zoomVelocity) * dt;
    zoomPunch = std::clamp(zoomPunch + zoomVelocity * dt, 0.f, 0.105f);
    cameraRollVelocity += (-125.f * cameraRoll - 24.f * cameraRollVelocity) * dt;
    cameraRoll = std::clamp(cameraRoll + cameraRollVelocity * dt, -0.07f, 0.07f);

    for (std::size_t i = 0; i < impactShockwaves.size();) {
        impactShockwaves[i].age += dt;
        if (impactShockwaves[i].age >= impactShockwaves[i].duration) {
            impactShockwaves.erase(impactShockwaves.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        ++i;
    }
}

void Game::Impl::triggerImpact(float strength, float worldX, float worldY,
                       float hitStop, float flash) {
    strength = std::clamp(strength, 0.f, 1.f);
    const float side = worldX < camX + W * 0.5f ? 1.f : -1.f;
    shakeVelocityX = std::clamp(shakeVelocityX + side * strength * 230.f, -620.f, 620.f);
    shakeVelocityY = std::clamp(shakeVelocityY - strength * 125.f, -380.f, 380.f);
    zoomVelocity = std::clamp(zoomVelocity + strength * 0.68f, -1.5f, 1.5f);
    cameraRollVelocity = std::clamp(cameraRollVelocity - side * strength * 0.58f, -1.1f, 1.1f);
    hitStopTimer = std::max(hitStopTimer, hitStop);
    if (flash > 0.f) {
        lightningTimer = std::max(lightningTimer, 0.11f);
        lightningStrength = std::max(lightningStrength, std::clamp(flash, 0.f, 1.f));
    }
    if (strength >= 0.35f) {
        if (impactShockwaves.size() >= 5) impactShockwaves.erase(impactShockwaves.begin());
        impactShockwaves.push_back({worldX, worldY, 0.f, 0.42f, strength, 155.f + 45.f * strength});
    }
}

float Game::Impl::smooth01(float value) {
    value = std::clamp(value, 0.f, 1.f);
    return value * value * (3.f - 2.f * value);
}

WeatherState Game::Impl::currentWeather() const {
    const float phase = std::fmod(time / 48.f, 1.f);
    const float precipitation =
        smooth01((phase - 0.12f) / 0.08f) *
        (1.f - smooth01((phase - 0.37f) / 0.08f));
    const float gust =
        smooth01((phase - 0.48f) / 0.08f) *
        (1.f - smooth01((phase - 0.74f) / 0.08f));
    const bool coldBiome = (std::max(1, level) - 1) % 9 == 4;
    return {coldBiome ? 0.f : precipitation,
            coldBiome ? precipitation : 0.f, gust};
}

float Game::Impl::hash01(float value) {
    const float raw = std::sin(value * 12.9898f + 78.233f) * 43758.5453f;
    return raw - std::floor(raw);
}

bool Game::Impl::grassIsCut(float x, float y) const {
    for (const GrassCut& cut : grassCuts)
        if (cut.expiresAt > time && std::fabs(cut.x - x) < 1.f &&
            std::fabs(cut.y - y) < 1.f) return true;
    return false;
}

void Game::Impl::spawnFoliageBurst(float x, float y) {
    constexpr Color leafColors[] = {
        {0.24f, 0.68f, 0.22f, 1.f},
        {0.52f, 0.82f, 0.24f, 1.f},
        {0.88f, 0.66f, 0.20f, 1.f}
    };
    for (int i = 0; i < 3; ++i) {
        if (foliageParticles.size() >= 120) foliageParticles.erase(foliageParticles.begin());
        foliageParticles.push_back({x, y, rf(-95.f, 95.f), rf(35.f, 145.f),
                                    0.f, rf(0.7f, 1.4f), rf(4.f, 7.f),
                                    leafColors[rng() % 3]});
    }
}

void Game::Impl::cutGrassNearPlayer() {
    constexpr float bladeSpacing = 12.f;
    for (const Platform& platform : plats) {
        if (!platform.solid || platform.t != P_NORMAL ||
            std::fabs(platform.y - (pl.y + pl.h * 0.55f)) > 78.f) continue;
        for (float offset = 6.f; offset < platform.w - 6.f; offset += bladeSpacing) {
            const float bladeX = platform.x + offset;
            const float forward = (bladeX - pl.x) * faceDir;
            if (forward < -8.f || forward > 112.f ||
                grassIsCut(bladeX, platform.y)) continue;
            if (grassCuts.size() >= 360) grassCuts.erase(grassCuts.begin());
            grassCuts.push_back({bladeX, platform.y, time + 8.f});
            spawnFoliageBurst(bladeX, platform.y + 8.f);
        }
    }
}

void Game::Impl::updateFoliageParticles(float dt) {
    const float wind = currentWeather().gust;
    for (std::size_t i = 0; i < foliageParticles.size();) {
        FoliageParticle& leaf = foliageParticles[i];
        leaf.age += dt;
        if (leaf.age >= leaf.lifetime) {
            foliageParticles.erase(foliageParticles.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        leaf.x += (leaf.vx + wind * 85.f + std::sin(leaf.age * 8.f) * 20.f) * dt;
        leaf.y += leaf.vy * dt;
        leaf.vy -= 280.f * dt;
        ++i;
    }
    grassCuts.erase(std::remove_if(grassCuts.begin(), grassCuts.end(),
                                   [&](const GrassCut& cut) { return cut.expiresAt <= time; }),
                    grassCuts.end());
}

void Game::Impl::step(float dt) {
    audio.updateMusic();
    if (settingsMenuOpen) {
        clearEdges();
        return;
    }
    const bool hitStopActive = hitStopTimer > 0.f;
    updateScreenEffects(dt);
    if (hitStopActive && !showPrologue) return;
    if (volumeDownEdge || volumeUpEdge)
        audio.setVolume(audio.volume() + (volumeUpEdge ? 0.1f : 0.f) - (volumeDownEdge ? 0.1f : 0.f));
    if (showPrologue) {
        prologueTime += dt;
        if (enterEdge || jumpEdge) {
            if (prologuePage + 1 < 4) {
                prologuePage++;
            } else {
                showPrologue = false;
                openingMessageTimer = 7.f;
                titleTimer = 9.f;
            }
        }
        clearEdges();
        return;
    }
    if (levelCheatEdge > 0) {
        const int startingLevel = levelCheatEdge;
        newGame(startingLevel);
        clearEdges();
        return;
    }
    if (platformSelectMode) {
        if (transformEdge || escapeEdge) {
            platformSelectMode = false;
            audio.play(SoundEffect::SelectionCancel);
        }
        else if (selectionClickEdge && randomizeSelectedPlatform()) platformSelectMode = false;
        clearEdges();
        return;
    }
    if (transformEdge && platformTypeCharges > 0 && !over && !arrived) {
        platformSelectMode = true;
        audio.play(SoundEffect::SelectionOpen);
        clearEdges();
        return;
    }
    time += dt;
    if (!arrived) levelElapsedTime += dt;
    if (slowTimeEdge && slowTimeCharges > 0 && !arrived && !over) {
        --slowTimeCharges;
        slowTimeTimer = SLOW_TIME_DURATION;
    }
    const float worldDt = dt * (slowTimeTimer > 0.f ? SLOW_TIME_SCALE :
                                netSlowTimer > 0.f ? 0.6f : 1.f);
    worldTime += worldDt;
    slowTimeTimer = std::max(0.f, slowTimeTimer - dt);
    netSlowTimer = std::max(0.f, netSlowTimer - dt);
    saberSlashTimer = std::max(0.f, saberSlashTimer - dt);
    saberSlashCooldown = std::max(0.f, saberSlashCooldown - dt);
    titleTimer -= dt;
    openingMessageTimer = std::max(0.f, openingMessageTimer - dt);
    exitMessageTimer = std::max(0.f, exitMessageTimer - dt);
    rivalMessageTimer = std::max(0.f, rivalMessageTimer - dt);
    damageSoundTimer = std::max(0.f, damageSoundTimer - dt);
    levelFlash = std::max(0.f, levelFlash - dt);
    landingSquashTimer = std::max(0.f, landingSquashTimer - dt);
    jumpStretchTimer = std::max(0.f, jumpStretchTimer - dt);
    playerHurtTimer = std::max(0.f, playerHurtTimer - dt);
    respawnEffectTimer = std::max(0.f, respawnEffectTimer - dt);
    checkpointPulseTimer = std::max(0.f, checkpointPulseTimer - dt);
    checkpointNotifyTimer = std::max(0.f, checkpointNotifyTimer - dt);
    chestNotifyTimer = std::max(0.f, chestNotifyTimer - dt);
    updateBloodParticles(dt);
    updateFoliageParticles(dt);
    if (over) {
        if (enterEdge) newGame();
        clearEdges();
        return;
    }
    if (arrived) {
        arrivedTimer = std::max(0.f, arrivedTimer - dt);
        if (enterEdge || jumpEdge || arrivedTimer <= 0.f) loadLevel(level + 1);
        clearEdges();
        return;
    }
    updatePursuitZone(dt);
    updatePowerupTimers(dt);
    updatePlatforms(worldDt);
    updatePulledPlatform(worldDt);
    updateHazards(worldDt);
    bool wasInTransit = carRiding || rocketRiding || netActive || catapultActive;
    updatePlayer(dt);
    wasInTransit = wasInTransit || carRiding || rocketRiding || netActive || catapultActive;
    updateNetEnemies(worldDt);
    if (pursuitZone.warningTimer <= 0.f &&
        pl.x - pl.w * 0.5f <= pursuitZone.frontX)
        applyContactDamage(PURSUIT_ZONE_DAMAGE, dt);
    updatePatrolEnemies(worldDt);
    updateFallingObjects(worldDt, !wasInTransit && !over && !arrived);
    if (!over && !arrived) {
        updateJumperRespawns(worldDt);
        if (!wasInTransit) updateRivalEncounter(worldDt);
        for (auto& j : jumpers) updateJumper(j, worldDt);
        jumpers.erase(std::remove_if(jumpers.begin(), jumpers.end(),
                                     [](const Jumper& j) { return j.dead && j.playerKilled; }), jumpers.end());
        updateFireball(dt);
        updateEnemyProjectiles(worldDt, !wasInTransit);
        if (!wasInTransit && !over) {
            if (rEdge && !arrived && jumping && !pl.grounded &&
                saberSlashCooldown <= 0.f)
                performSaberSlash();
            collidePlayerJumpers(dt);
            jumpers.erase(std::remove_if(jumpers.begin(), jumpers.end(),
                                         [](const Jumper& j) { return j.dead && j.playerKilled; }), jumpers.end());
            collidePatrolEnemies(dt);
            collideHazards(dt);
            updateCoins();
            if (pl.grounded && pl.ground == 1) {
                if (levelObjectivesMet()) {
                    arrived = true; arrivedTimer = 12.f; bonus += 100 * level; invuln = 99.f;
                    captureLevelResults();
                    audio.play(SoundEffect::LevelComplete);
                } else if (!exitBlocked) {
                    exitBlocked = true;
                    exitMessageTimer = 3.f;
                }
            } else {
                exitBlocked = false;
            }
        }
    }
    updateGhost(dt);
    score = bonus;
    if (invuln > 0 && !arrived) invuln -= dt;
    // camera follows the player only
    float tx = std::clamp(pl.x - W * 0.42f + faceDir * 60.f, 0.f, worldW - W);
    float ty = std::clamp(pl.y - 330.f, 0.f, WH - H);
    float k = 1.f - std::exp(-5.f * dt);
    camX += (tx - camX) * k;
    camY += (ty - camY) * k;
    clearEdges();
}

Color Game::Impl::clearColor() const { return {0.05f, 0.05f, 0.1f, 1}; }

int Game::Impl::frameLimit() const { return settingsFrameLimit; }

void Game::Impl::updateTitle() {
    char buf[512];
    float prog = std::clamp(pl.x / plats[1].x, 0.f, 1.f) * 100.f;
    if (showPrologue)
        std::snprintf(buf, sizeof buf, "VkJumper | Prologue %d/4 - press Enter or Space to continue", prologuePage + 1);
    else if (over)
        std::snprintf(buf, sizeof buf, "VkJumper | GAME OVER - Score %d (reached level %d) | press ENTER to retry", score, level);
    else if (platformSelectMode)
        std::snprintf(buf, sizeof buf, "VkJumper | PAUSED - Click a platform to randomize its type | T or Esc to cancel");
    else if (arrived)
        std::snprintf(buf, sizeof buf, "VkJumper | DESTINATION REACHED! Level %d complete | Score %d", level, score);
    else
        std::snprintf(buf, sizeof buf, "VkJumper | Level %d | Lives %d | Score %d | Journey %d%% | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s",
                      level, lives, score, (int)prog, titleTimer > 0 ? featureText(level) : "Meet both goals, then reach the flag",
                      carCharges > 0 ? "Press C for space car" : "Space car depleted",
                      fireCharges > 0 ? "Press F to fire" : "Fire shots depleted",
                      flamethrowerActive ? "Flamethrower active" :
                      flamethrowerCharges > 0 ? "Press X for flamethrower" : "Flamethrower depleted",
                      netEnemyHeld ? "Press G to throw the enemy" :
                      netCharges > 0 ? "Press G to catch or grapple" : "Net depleted",
                      catapultCharges > 0 ? "Press B to catapult" : "Catapults depleted",
                      platformPullCharges > 0 ? "Press H to pull a platform" : "Rope pulls depleted",
                      bridgeCharges > 0 ? "Press V for temporary bridge" : "Bridges depleted",
                      rocketCharges > 0 ? "Press Y to ride a rocket" : "Rockets depleted",
                      platformTypeCharges > 0 ? "Press T to choose a platform" : "Platform changes depleted",
                      slowTimeCharges > 0 ? "Press Z to slow time" : "Slow time depleted");
    glfwSetWindowTitle(win, buf);
}

void Game::Impl::clearEdges() { jumpEdge = downEdge = rEdge = enterEdge = carEdge = fireEdge = flamethrowerEdge = netEdge = catapultEdge = platformPullEdge = bridgeEdge = rocketEdge = transformEdge = slowTimeEdge = selectionClickEdge = escapeEdge = volumeDownEdge = volumeUpEdge = false; levelCheatEdge = 0; }

float Game::Impl::rf(float a, float b) { return a + (b - a) * (rng() / 4294967296.0f); }

float Game::Impl::SY(float wy) const { return H - (wy - camY); }

float Game::Impl::riseSpeed() const { return std::min(105.f, 28.f + 6.f * level); }

float Game::Impl::incomingDamageScale() const { return 1.f + 0.025f * std::clamp(level - 1, 0, 12); }

const char* Game::Impl::featureText(int lv) {
    switch (lv) {
        case 1: return "Prison escape | Coin trail + moving platforms";
        case 2: return "NEW: Fire Spitter | Checkpoints + springs";
        case 3: return "NEW: Armored Bulwark | Watch moving hazards";
        case 4: return "NEW: Skitter + Bee | Teleport platforms";
        case 5: return "NEW: Glider | Ice + double jump";
        case 6: return "NEW: Blinker | Conveyors";
        case 7: return "NEW: Frostling + Toxic Jumper | Blinking platforms";
        case 8: return "NEW: Alpha | Spikes ahead";
        case 9: return "NEW: Wraith + Gale Jumper | More moving platforms";
        case 10: return "NEW: Titan | More of everything";
        default: return "All Jumper species return, in greater numbers!";
    }
}

int Game::Impl::boundKey(KeyAction action) const {
    return keyBindings[static_cast<std::size_t>(action)];
}

bool Game::Impl::validRebindKey(int key) const {
        const bool numberKey = (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) ||
                               (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9);
        return key >= GLFW_KEY_SPACE && key <= GLFW_KEY_LAST && !numberKey &&
               key != GLFW_KEY_ESCAPE && key != GLFW_KEY_ENTER &&
               key != GLFW_KEY_TAB && key != GLFW_KEY_BACKSPACE &&
               key != GLFW_KEY_MINUS && key != GLFW_KEY_EQUAL &&
               key != GLFW_KEY_KP_ADD && key != GLFW_KEY_KP_SUBTRACT;
    }

bool Game::Impl::keyAlreadyBound(int key, std::size_t except) const {
        for (std::size_t i = 0; i < keyBindings.size(); ++i)
            if (i != except && keyBindings[i] == key) return true;
        return false;
    }

std::string Game::Impl::keyName(int key) const {
        if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
            return std::string(1, static_cast<char>('A' + key - GLFW_KEY_A));
        if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)
            return std::string(1, static_cast<char>('0' + key - GLFW_KEY_0));
        if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F25)
            return "F" + std::to_string(key - GLFW_KEY_F1 + 1);
        if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9)
            return "KP" + std::to_string(key - GLFW_KEY_KP_0);
        switch (key) {
            case GLFW_KEY_SPACE: return "SPACE";
            case GLFW_KEY_LEFT: return "LEFT";
            case GLFW_KEY_RIGHT: return "RIGHT";
            case GLFW_KEY_UP: return "UP";
            case GLFW_KEY_DOWN: return "DOWN";
            case GLFW_KEY_LEFT_SHIFT: return "L-SHIFT";
            case GLFW_KEY_RIGHT_SHIFT: return "R-SHIFT";
            case GLFW_KEY_LEFT_CONTROL: return "L-CTRL";
            case GLFW_KEY_RIGHT_CONTROL: return "R-CTRL";
            case GLFW_KEY_LEFT_ALT: return "L-ALT";
            case GLFW_KEY_RIGHT_ALT: return "R-ALT";
            case GLFW_KEY_KP_ADD: return "KP+";
            case GLFW_KEY_KP_SUBTRACT: return "KP-";
            default: break;
        }
        const char* name = glfwGetKeyName(key, 0);
        return name ? std::string(name) : "KEY";
    }

std::string_view Game::Impl::translate(std::string_view english) const {
        if (!languageTurkish) return english;
        if (english == "SETTINGS") return "AYARLAR";
        if (english == "ESC TO RESUME") return "ESC DEVAM";
        if (english == "DISPLAY MODE") return "GORUNTU MODU";
        if (english == "RESOLUTION") return "COZUNURLUK";
        if (english == "FRAME LIMIT") return "FPS SINIRI";
        if (english == "SHADERS") return "GOLGELENDIRME";
        if (english == "SOUND") return "SES";
        if (english == "MASTER VOLUME") return "ANA SES";
        if (english == "LANGUAGE") return "DIL";
        if (english == "WORLD THEME") return "DUNYA TEMASI";
        if (english == "CONTROLS") return "KONTROLLER";
        if (english == "RESUME GAME") return "OYUNA DON";
        if (english == "QUIT GAME") return "CIKIS";
        if (english == "LEVEL") return "BOLUM";
        if (english == "EDIT") return "DUZENLE";
        if (english == "ENGLISH") return "INGILIZCE";
        if (english == "TURKISH") return "TURKCE";
        if (english == "FANTASY ADVENTURE") return "FANTASTIK MACERA";
        if (english == "ANCIENT CIVILIZATIONS") return "ESKI UYGARLIKLAR";
        if (english == "STYLIZED NATURE") return "STILIZE DOGA";
        if (english == "DARK GOTHIC") return "KARANLIK GOTIK";
        if (english == "FUTURISTIC SCI-FI") return "FUTURISTIK BILIMKURGU";
        if (english == "ARCANE DREAMSCAPE") return "BUYULU DUSLER";
        if (english == "MOVE") return "HAREKET";
        if (english == "DROP") return "DUS";
        if (english == "JUMP") return "ZIPLA";
        if (english == "SABER") return "KILIC";
        if (english == "CAR") return "ARAC";
        if (english == "FIRE") return "ATES";
        if (english == "NET") return "AG";
        if (english == "CAT") return "FIRLAT";
        if (english == "TYPE") return "TUR";
        if (english == "PULL") return "CEK";
        if (english == "BRIDGE") return "KOPRU";
        if (english == "ROCKET") return "ROKET";
        if (english == "FLAME") return "ALEV";
        if (english == "SLOW") return "YAVAS";
        if (english == "SHADERS ON") return "GOLGELENDIRME ACIK";
        if (english == "SHADERS OFF") return "GOLGELENDIRME KAPALI";
        if (english == "FULLSCREEN") return "TAM EKRAN";
        if (english == "WINDOWED") return "PENCERELI";
        if (english == "ON") return "ACIK";
        if (english == "OFF") return "KAPALI";
        if (english == "CONTROL BINDINGS") return "TUS ATAMALARI";
        if (english == "ENTER REBIND  BACKSPACE DEFAULT") return "ENTER DEGISTIR  BACKSPACE VARSAYILAN";
        if (english == "ESC TO RETURN") return "ESC GERI";
        if (english == "PRESS A KEY") return "BIR TUSA BAS";
        if (english == "KEY IN USE / RESERVED") return "TUS KULLANIMDA / AYRILMIS";
        if (english == "MOVE LEFT") return "SOLA HAREKET";
        if (english == "MOVE RIGHT") return "SAGA HAREKET";
        if (english == "DROP THROUGH") return "ASAGI GEC";
        if (english == "SPACE CAR") return "UZAY ARACI";
        if (english == "FIRE SHOT") return "ATES";
        if (english == "FLAMETHROWER") return "ALEV MAKINESI";
        if (english == "NET GRAPPLE") return "AG";
        if (english == "CATAPULT") return "FIRLATICI";
        if (english == "ROPE PULL") return "IP CEKME";
        if (english == "TEMPORARY BRIDGE") return "GECICI KOPRU";
        if (english == "PLATFORM TYPE") return "PLATFORM TURU";
        if (english == "SLOW TIME") return "ZAMANI YAVASLAT";
        if (english == "UP DOWN MOVE  LEFT RIGHT CHANGE  ENTER SELECT  ESC CLOSE")
            return "YUKARI ASAGI SEC  SOL SAG DEGISTIR  ENTER SEC  ESC KAPAT";
        if (english == "ARROWS / W S SELECT  ENTER / SPACE REBIND  BACKSPACE DEFAULT  ESC BACK")
            return "OKLAR / W S SEC  ENTER / SPACE DEGISTIR  BACKSPACE VARSAYILAN  ESC GERI";
        if (english == "LEVEL COMPLETE") return "BOLUM TAMAMLANDI";
        if (english == "RUN OVER") return "OYUN BITTI";
        if (english == "GOLD MEDAL") return "ALTIN MADALYA";
        if (english == "SILVER MEDAL") return "GUMUS MADALYA";
        if (english == "BRONZE MEDAL") return "BRONZ MADALYA";
        if (english == "TIME") return "SURE";
        if (english == "POINTS") return "PUAN";
        if (english == "COINS") return "ALTIN";
        if (english == "GEMS") return "CEVHER";
        if (english == "DAMAGE") return "HASAR";
        if (english == "KILLS") return "DUSMAN";
        if (english == "BEST") return "REKOR";
        if (english == "NEW PERSONAL BEST") return "YENI KISISEL REKOR";
        if (english == "ENTER / SPACE / JUMP TO CONTINUE") return "DEVAM: ENTER / SPACE / ZIPLA";
        if (english == "ENTER TO RETRY") return "YENIDEN BASLAT: ENTER";
        if (english == "CHECKPOINT SAVED") return "KONTROL NOKTASI KAYDEDILDI";
        if (english == "TREASURE FOUND") return "HAZINE BULUNDU";
        if (english == "POWER-UP ACQUIRED") return "GUC ARTISI ALINDI";
        if (english == "EXTRA LIFE") return "EKSTRA CAN";
        if (english == "EXIT LOCKED") return "CIKIS KILITLI";
        if (english == "ASH FRONT ADVANCING - MOVE RIGHT") return "KUL DUVARI YAKLASIYOR - SAGA KAC";
        return english;
    }

void Game::Impl::loadUserOptions() {
        std::ifstream file("vkjumper.cfg");
        if (!file) return;
        auto loadedBindings = DEFAULT_KEY_BINDINGS;
        std::string line;
        while (std::getline(file, line)) {
            if (line == "language=tr") {
                languageTurkish = true;
                continue;
            }
            if (line == "language=en") {
                languageTurkish = false;
                continue;
            }
            int loadedStyle = 0;
            if (std::sscanf(line.c_str(), "world_theme=%d", &loadedStyle) == 1) {
                if (loadedStyle >= 0 && loadedStyle < WORLD_ART_STYLE_COUNT)
                    worldArtStyle = loadedStyle;
                continue;
            }
            int action = -1, key = GLFW_KEY_UNKNOWN;
            if (std::sscanf(line.c_str(), "key.%d=%d", &action, &key) != 2 ||
                action < 0 || action >= static_cast<int>(KEY_ACTION_COUNT) ||
                !validRebindKey(key))
                continue;
            loadedBindings[static_cast<std::size_t>(action)] = key;
        }
        for (std::size_t i = 0; i < loadedBindings.size(); ++i)
            for (std::size_t j = i + 1; j < loadedBindings.size(); ++j)
                if (loadedBindings[i] == loadedBindings[j]) return;
        keyBindings = loadedBindings;
    }

void Game::Impl::saveUserOptions() const {
        std::ofstream file("vkjumper.cfg", std::ios::trunc);
        if (!file) {
            std::fprintf(stderr, "User settings: unable to write vkjumper.cfg.\n");
            return;
        }
        file << "language=" << (languageTurkish ? "tr" : "en") << '\n';
        file << "world_theme=" << worldArtStyle << '\n';
        for (std::size_t i = 0; i < keyBindings.size(); ++i)
            file << "key." << i << '=' << keyBindings[i] << '\n';
        if (!file)
            std::fprintf(stderr, "User settings: failed while writing vkjumper.cfg.\n");
    }

void Game::Impl::updateControlsMenuInput() {
        if (waitingForBinding) {
            for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
                if (!rawKeyPressed[static_cast<std::size_t>(key)]) continue;
                if (key == GLFW_KEY_ESCAPE) {
                    waitingForBinding = false;
                    bindingRejected = false;
                    return;
                }
                if (key == GLFW_KEY_BACKSPACE) {
                    keyBindings[static_cast<std::size_t>(controlsSelection)] =
                        DEFAULT_KEY_BINDINGS[static_cast<std::size_t>(controlsSelection)];
                    waitingForBinding = false;
                    bindingRejected = false;
                    saveUserOptions();
                    return;
                }
                const std::size_t action = static_cast<std::size_t>(controlsSelection);
                if (validRebindKey(key) && !keyAlreadyBound(key, action)) {
                    keyBindings[action] = key;
                    waitingForBinding = false;
                    bindingRejected = false;
                    saveUserOptions();
                } else {
                    bindingRejected = true;
                }
                return;
            }
            return;
        }

        if (rawKeyPressed[GLFW_KEY_ESCAPE]) {
            controlsMenuOpen = false;
            return;
        }
        if (rawKeyPressed[GLFW_KEY_UP] || rawKeyPressed[GLFW_KEY_W])
            controlsSelection = (controlsSelection + static_cast<int>(KEY_ACTION_COUNT) - 1) %
                                static_cast<int>(KEY_ACTION_COUNT);
        if (rawKeyPressed[GLFW_KEY_DOWN] || rawKeyPressed[GLFW_KEY_S])
            controlsSelection = (controlsSelection + 1) % static_cast<int>(KEY_ACTION_COUNT);
        if (rawKeyPressed[GLFW_KEY_BACKSPACE]) {
            const std::size_t action = static_cast<std::size_t>(controlsSelection);
            keyBindings[action] = DEFAULT_KEY_BINDINGS[action];
            saveUserOptions();
        }
        if (rawKeyPressed[GLFW_KEY_ENTER] || rawKeyPressed[GLFW_KEY_SPACE]) {
            waitingForBinding = true;
            bindingRejected = false;
        }
    }

