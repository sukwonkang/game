#include "game.h"
#include "audio.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#ifdef __ANDROID__
#include <chrono>
#endif
#include <limits>
#include <random>
#include <string_view>
#include <vector>

static constexpr float W = LOGICAL_WIDTH, H = LOGICAL_HEIGHT;

// =====================================================================================
//  Game: a BIG world. Travel from the start island to the destination flag.
//        Platforms rise forever (stand still and the ceiling spikes get you, fall and the
//        lava does). Jumpers hunt you. The camera only follows the player.
// =====================================================================================
static constexpr float G = 1900.f;         // gravity
static constexpr float JUMP_V = 760.f;     // ~152 px jump
static constexpr float SPRING_V = 1150.f;  // spring platform (~348 px)
static constexpr float PARACHUTE_FALL_SPEED = 320.f;
static constexpr float P_SPEED = 300.f;
static constexpr float JUMPER_FOLLOW_DISTANCE = 260.f;
static constexpr float WH = 2000.f;        // world height (world y is up)
static constexpr float CEIL_Y = WH - 18.f; // spikes
static constexpr float LAVA_Y = 12.f;      // lava top
static constexpr float SAFE_Y = 200.f;     // height of start/destination islands
static constexpr float ISLAND_W = 420.f;
static constexpr float SEG_W = 633.f;      // width of one platform column
static constexpr int PER = 23;             // platforms per column
static constexpr float PI_F = 3.14159265f;
static constexpr float BACKGROUND_PARALLAX_X = 0.14f;
static constexpr float BACKGROUND_PARALLAX_Y = 0.10f;
static constexpr float GHOST_LIFE_DURATION = 15.f;
static constexpr float MAX_PLAYER_HEALTH = 100.f;
static constexpr float JUMPER_DAMAGE_RATE = 40.f;
static constexpr float HAZARD_DAMAGE_RATE = 30.f;
static constexpr float SPIKE_DAMAGE_RATE = 62.f;
static constexpr float SLOW_TIME_DURATION = 5.f;
static constexpr float SLOW_TIME_SCALE = 0.25f;
static constexpr bool SHOW_PREQUEL = false;
static constexpr bool ENABLE_AIS = true;

enum PType { P_NORMAL, P_CAR_PLATFORM, P_PRISON, P_BROKEN, P_SPRING, P_TELEPORT, P_ICE, P_CONVEYOR, P_BLINK, P_SPIKE, P_MOVING, P_CHECKPOINT, P_BRIDGE, P_TILTING };
enum PowerType { POWER_NONE, POWER_SHIELD, POWER_SPEED, POWER_JUMP, POWER_PARACHUTE, POWER_HEALTH };

struct Platform {
    float x = 0, y = 0, oldY = 0, w = 100;  // y = top surface
    float tilt = 0, oldTilt = 0, tiltVelocity = 0;
    PType t = P_NORMAL;
    float baseX = 0, amp = 0, spd = 1, phase = 0;
    float dx = 0, carry = 0;
    float timer = 0, tcool = 0, flash = 0, alpha = 1.f;
    int state = 0;            // broken: 0 ok, 1 cracking, 2 fallen
    int seg = -1;             // column index (-1 = fixed island)
    PowerType power = POWER_NONE;
    bool fixed = false, stood = false, solid = true, coin = false;
};

struct Actor {
    float x = 0, y = 0;  // x = centre, y = feet
    float vx = 0, vy = 0;
    float w = 28, h = 40;
    bool grounded = false;
    int ground = -1;
    float drop = 0;
};

enum class JumperSpecies {
    STALKER, HOPPER, DASHER, SPITTER, BULWARK,
    SKITTER, GLIDER, BLINKER, FROSTLING, ALPHA, WRAITH, TITAN, TOXIC, GALE
};

enum class RivalMode { HUNT, WINDUP, STRIKE, RECOVER };

struct Jumper {
    Actor a;
    float delay = 0, stun = 0, seed = 0, abilityCooldown = 0, abilityTimer = 0, shotCooldown = 0;
    float spawnX = 0, spawnY = 0, respawnTimer = 0;
    float rivalTimer = 0, rivalCooldown = 0, rivalTargetX = 0, rivalTargetY = 0;
    int armor = 0, spawnPlatform = -1, spawnArmor = 0;
    int recoveryPlatform = -1, recoveryJumpsRemaining = 3;
    JumperSpecies species = JumperSpecies::STALKER;
    RivalMode rivalMode = RivalMode::HUNT;
    bool guardian = false, rival = false, rivalIntercept = false, dead = false, playerKilled = false;
};

struct Cloud {
    float x = 0, y = 0, w = 0, h = 0, shape = 0;
};

struct BackgroundStar {
    float x = 0, y = 0, size = 1;
};

struct CelestialBody {
    float x = 0, y = 0, radius = 0;
    int palette = 0;
    bool ringed = false;
};

struct BackgroundTheme {
    Color skyTop, skyBottom, cloud, moon, planet, accent, star, farMountain, nearMountain;
};

struct ScreenResolution {
    int width;
    int height;
    int refreshRate;
};

struct Hazard {
    float x = 0, y = 0, baseX = 0, amp = 0, speed = 1, phase = 0;
};

struct Fireball {
    float x = 0, y = 0, lifetime = 0;
    int direction = 1;
};

enum class EnemyProjectileType { FIRE, FROST, TOXIC, GUST };

struct EnemyProjectile {
    float x = 0, y = 0, vx = 0, vy = 0, lifetime = 0;
    EnemyProjectileType type = EnemyProjectileType::FIRE;
};

struct BloodParticle {
    float x = 0, y = 0, vx = 0, vy = 0, life = 0, maxLife = 0, size = 0;
    Color color{};
};

enum class FallingObjectType { BOMB, POWERUP };

struct FallingObject {
    FallingObjectType type = FallingObjectType::BOMB;
    PowerType power = POWER_NONE;
    float x = 0, y = 0, vx = 0, vy = 0, size = 18.f;
    float fuse = 0, lifetime = 0, spin = 0, platformOffsetX = 0;
    int ground = -1;
    bool landed = false;
};

struct BlastEffect {
    float x = 0, y = 0, radius = 0, lifetime = 0;
};

static const BackgroundTheme& backgroundThemeForLevel(int level) {
    static constexpr BackgroundTheme themes[] = {
        {{0.035f, 0.08f, 0.19f, 1}, {0.26f, 0.42f, 0.55f, 1}, {0.65f, 0.79f, 0.88f, 0.18f}, {0.78f, 0.88f, 0.95f, 0.94f}, {0.31f, 0.65f, 0.56f, 0.94f}, {0.98f, 0.73f, 0.43f, 1}, {0.88f, 0.96f, 1.f, 0.52f}, {0.18f, 0.31f, 0.39f, 0.54f}, {0.055f, 0.12f, 0.19f, 0.80f}},
        {{0.17f, 0.035f, 0.07f, 1}, {0.57f, 0.19f, 0.13f, 1}, {0.78f, 0.56f, 0.48f, 0.15f}, {0.97f, 0.78f, 0.58f, 0.94f}, {0.67f, 0.20f, 0.16f, 0.94f}, {0.99f, 0.51f, 0.22f, 1}, {1.f, 0.84f, 0.72f, 0.52f}, {0.34f, 0.14f, 0.18f, 0.54f}, {0.14f, 0.045f, 0.08f, 0.80f}},
        {{0.025f, 0.075f, 0.14f, 1}, {0.20f, 0.33f, 0.41f, 1}, {0.58f, 0.72f, 0.78f, 0.15f}, {0.78f, 0.90f, 0.95f, 0.94f}, {0.38f, 0.59f, 0.65f, 0.94f}, {0.38f, 0.83f, 0.88f, 1}, {0.80f, 0.94f, 1.f, 0.52f}, {0.13f, 0.24f, 0.31f, 0.54f}, {0.035f, 0.09f, 0.15f, 0.80f}},
        {{0.07f, 0.035f, 0.20f, 1}, {0.14f, 0.38f, 0.55f, 1}, {0.63f, 0.64f, 0.92f, 0.16f}, {0.76f, 0.72f, 1.f, 0.94f}, {0.34f, 0.76f, 0.83f, 0.94f}, {0.94f, 0.53f, 0.98f, 1}, {0.89f, 0.85f, 1.f, 0.52f}, {0.16f, 0.16f, 0.37f, 0.54f}, {0.055f, 0.065f, 0.19f, 0.80f}},
        {{0.035f, 0.09f, 0.23f, 1}, {0.36f, 0.63f, 0.79f, 1}, {0.78f, 0.89f, 0.97f, 0.20f}, {0.84f, 0.95f, 1.f, 0.94f}, {0.48f, 0.68f, 0.94f, 0.94f}, {0.39f, 0.83f, 0.98f, 1}, {0.91f, 0.98f, 1.f, 0.52f}, {0.20f, 0.35f, 0.52f, 0.54f}, {0.07f, 0.16f, 0.29f, 0.80f}},
        {{0.16f, 0.065f, 0.10f, 1}, {0.60f, 0.31f, 0.19f, 1}, {0.89f, 0.66f, 0.48f, 0.14f}, {0.98f, 0.79f, 0.56f, 0.94f}, {0.66f, 0.32f, 0.21f, 0.94f}, {0.99f, 0.65f, 0.25f, 1}, {1.f, 0.88f, 0.68f, 0.52f}, {0.34f, 0.19f, 0.18f, 0.54f}, {0.15f, 0.07f, 0.08f, 0.80f}},
        {{0.12f, 0.045f, 0.23f, 1}, {0.43f, 0.24f, 0.50f, 1}, {0.76f, 0.62f, 0.86f, 0.17f}, {0.93f, 0.73f, 0.91f, 0.94f}, {0.55f, 0.30f, 0.79f, 0.94f}, {0.98f, 0.63f, 0.82f, 1}, {0.97f, 0.84f, 1.f, 0.52f}, {0.28f, 0.16f, 0.39f, 0.54f}, {0.12f, 0.065f, 0.20f, 0.80f}},
        {{0.13f, 0.025f, 0.06f, 1}, {0.50f, 0.10f, 0.11f, 1}, {0.75f, 0.39f, 0.35f, 0.15f}, {1.f, 0.67f, 0.44f, 0.94f}, {0.65f, 0.13f, 0.17f, 0.94f}, {1.f, 0.33f, 0.12f, 1}, {1.f, 0.73f, 0.58f, 0.52f}, {0.27f, 0.09f, 0.13f, 0.54f}, {0.10f, 0.035f, 0.06f, 0.80f}},
        {{0.055f, 0.035f, 0.17f, 1}, {0.25f, 0.18f, 0.48f, 1}, {0.66f, 0.67f, 0.91f, 0.16f}, {0.79f, 0.82f, 1.f, 0.94f}, {0.54f, 0.42f, 0.87f, 0.94f}, {0.43f, 0.90f, 0.96f, 1}, {0.90f, 0.90f, 1.f, 0.52f}, {0.19f, 0.16f, 0.37f, 0.54f}, {0.07f, 0.06f, 0.18f, 0.80f}}
    };
    const int index = (std::max(1, level) - 1) % (sizeof(themes) / sizeof(themes[0]));
    return themes[index];
}

class Game::Impl {
public:
    GLFWwindow* win = nullptr;
    void init(GLFWwindow* w) {
        win = w;
        initDisplaySettings();
        audio.init();
        newGame();
        if (!SHOW_PREQUEL) openingMessageTimer = 7.f;
    }

    void input() {
        auto K = [&](int k) { return glfwGetKey(win, k) == GLFW_PRESS; };
        left = K(GLFW_KEY_A) || K(GLFW_KEY_LEFT);
        right = K(GLFW_KEY_D) || K(GLFW_KEY_RIGHT);
        bool j = K(GLFW_KEY_SPACE) || K(GLFW_KEY_W) || K(GLFW_KEY_UP);
        bool d = K(GLFW_KEY_S) || K(GLFW_KEY_DOWN);
        bool r = K(GLFW_KEY_R), e = K(GLFW_KEY_ENTER), c = K(GLFW_KEY_C), f = K(GLFW_KEY_F), x = K(GLFW_KEY_X), g = K(GLFW_KEY_G), b = K(GLFW_KEY_B), h = K(GLFW_KEY_H), v = K(GLFW_KEY_V), y = K(GLFW_KEY_Y), t = K(GLFW_KEY_T), z = K(GLFW_KEY_Z), esc = K(GLFW_KEY_ESCAPE);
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

    void initDisplaySettings() {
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

    bool applyDisplayResolution() {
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

    void setFullscreen(bool enabled) {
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

    int settingsRowAtCursor() const {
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

    void adjustSettingsSelection(int direction) {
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
            default:
                break;
        }
    }

    void activateSettingsSelection() {
        if (settingsSelection <= 4) {
            adjustSettingsSelection(1);
        } else if (settingsSelection == 6) {
            settingsMenuOpen = false;
            settingsUpHeld = settingsDownHeld = settingsLeftHeld = settingsRightHeld = false;
        } else if (settingsSelection == 7) {
            glfwSetWindowShouldClose(win, GLFW_TRUE);
        }
    }

    void handleSettingsMenuInput(bool up, bool down, bool left, bool right,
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

    void step(float dt) {
        audio.updateMusic();
        if (settingsMenuOpen) {
            clearEdges();
            return;
        }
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
        if (transformEdge && !platformTypeChangeUsed && !over && !arrived) {
            platformSelectMode = true;
            audio.play(SoundEffect::SelectionOpen);
            clearEdges();
            return;
        }
        time += dt;
        if (!arrived) levelElapsedTime += dt;
        if (slowTimeEdge && !slowTimeUsed && !arrived && !over) {
            slowTimeUsed = true;
            slowTimeTimer = SLOW_TIME_DURATION;
        }
        const float worldDt = dt * (slowTimeTimer > 0.f ? SLOW_TIME_SCALE : 1.f);
        worldTime += worldDt;
        slowTimeTimer = std::max(0.f, slowTimeTimer - dt);
        saberSlashTimer = std::max(0.f, saberSlashTimer - dt);
        saberSlashCooldown = std::max(0.f, saberSlashCooldown - dt);
        titleTimer -= dt;
        openingMessageTimer = std::max(0.f, openingMessageTimer - dt);
        exitMessageTimer = std::max(0.f, exitMessageTimer - dt);
        rivalMessageTimer = std::max(0.f, rivalMessageTimer - dt);
        damageSoundTimer = std::max(0.f, damageSoundTimer - dt);
        levelFlash = std::max(0.f, levelFlash - dt);
        updateBloodParticles(dt);
        if (over) {
            if (enterEdge) newGame();
            clearEdges();
            return;
        }
        updatePowerupTimers(dt);
        updatePlatforms(worldDt);
        updatePulledPlatform(worldDt);
        updateHazards(worldDt);
        bool wasInTransit = carRiding || rocketRiding || netActive || catapultActive;
        updatePlayer(dt);
        wasInTransit = wasInTransit || carRiding || rocketRiding || netActive || catapultActive;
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
                collideHazards(dt);
                updateCoins();
                if (pl.grounded && pl.ground == 1) {
                    if (levelObjectivesMet()) {
                        arrived = true; arrivedTimer = 2.6f; bonus += 100 * level; invuln = 99.f;
                        audio.play(SoundEffect::LevelComplete);
                    } else if (!exitBlocked) {
                        exitBlocked = true;
                        exitMessageTimer = 3.f;
                    }
                } else {
                    exitBlocked = false;
                }
            }
        } else if (arrived) {
            arrivedTimer -= dt;
            if (arrivedTimer <= 0) loadLevel(level + 1);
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

    Color clearColor() const { return {0.05f, 0.05f, 0.1f, 1}; }
    int frameLimit() const { return settingsFrameLimit; }

    void updateTitle() {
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
                          carUsed ? "Space car used" : "Press C to summon the space car",
                          fireUsed ? "Fire shot used" : "Press F to fire once",
                          flamethrowerActive ? "Flamethrower active" : flamethrowerUsed ? "Flamethrower used" : "Press X for 4s flamethrower",
                          netUsed ? "Net grapple used" : "Press G for net grapple",
                          catapultUsed ? "Catapult used" : "Press B to catapult",
                          platformPullUsed ? "Rope pull used" : "Press H to pull a platform",
                          bridgeUsed ? "Bridge used" : "Press V for temporary bridge",
                          rocketUsed ? "Rocket used" : "Press Y to ride a rocket",
                          platformTypeChangeUsed ? "Platform type change used" : "Press T to choose a platform",
                          slowTimeUsed ? "Slow time used" : "Press Z to slow time once");
        glfwSetWindowTitle(win, buf);
    }

    // ------------------------------------------------------------------ drawing
    void draw(Renderer& R) {
        R.setShadersEnabled(shadersEnabled);
        if (showPrologue) {
            drawPrologue(R);
#ifdef __ANDROID__
            drawMobileFps(R);
            if (!settingsMenuOpen) drawMobileControls(R);
#endif
            if (settingsMenuOpen) drawSettingsMenu(R);
            return;
        }
        const BackgroundTheme& theme = backgroundThemeForLevel(level);
        R.background(theme.skyTop, theme.skyBottom, time);
        drawCelestialBackdrop(R, theme);
        drawBackgroundClouds(R, theme);
        drawDistantMountains(R, theme);
        // rising lines show the world is moving up
        //float off = std::fmod(scroll, 90.f);
        //for (int i = -2; i < 14; i++) R.rect(0, SY(i * 90.f + off), W, 2, {1, 1, 1, 0.05f});

        // world edges
        if (camX < 0) R.rect(0, 0, -camX, H, {0, 0, 0, 1});
        float rightEdge = worldW - camX;
        if (rightEdge < W) R.rect(rightEdge, 0, W - rightEdge, H, {0.02f, 0.02f, 0.05f, 1});

        // destination beacon
        const Platform& d = plats[1];
        float bx = d.x + d.w * 0.5f - camX;
        if (bx > -100 && bx < W + 100) R.quad(bx - 30, 0, 60, H, {1.f, 0.9f, 0.3f, 0.0f}, {1.f, 0.9f, 0.3f, 0.22f});

        drawPrisoner(R);
        for (auto& p : plats) drawPlatform(R, p);
        for (auto& p : plats) {
            if (!p.coin || !p.solid) continue;
            float cx = p.x + p.w * 0.5f - camX, cy = SY(p.y + 55.f);
            if (cx < -20 || cx > W + 20 || cy < -20 || cy > H + 20) continue;
            float s = 7.f + 2.f * std::sin(time * 6.f + p.x);
            R.rect(cx - s, cy - 9, s * 2, 18, {1.f, 0.85f, 0.15f, 1});
            R.rect(cx - s * 0.5f, cy - 5, s, 10, {1.f, 0.96f, 0.6f, 1});
        }
        for (const Platform& p : plats) drawPowerup(R, p);
        // flag
        float gx = bx, gy = SY(d.y);
        R.rect(gx - 2, gy - 100, 4, 100, {0.95f, 0.95f, 0.95f, 1});
        R.rect(gx + 2, gy - 100, 40 + std::sin(time * 5.f) * 3.f, 26, {1.f, 0.82f, 0.1f, 1});

        for (const Hazard& h : hazards) drawHazard(R, h);
        for (auto& j : jumpers) {
            if (j.rival && j.rivalMode == RivalMode::WINDUP) drawRivalTarget(R, j);
            drawJumper(R, j);
        }
        for (const EnemyProjectile& projectile : enemyProjectiles) drawEnemyProjectile(R, projectile);
        drawFallingObjects(R);
        if (carRiding) drawSpacecar(R);
        if (netActive) drawNetGrapple(R);
        if (platformPullActive) drawPlatformPullRope(R);
        if (catapultActive) drawCatapult(R);
        if (fireActive) drawFireball(R);
        for (const Fireball& flame : flameShots) drawFlamethrower(R, flame);
        if (ghostLifeTimer > 0) drawGhost(R);
        drawPlayer(R);
        if (rocketRiding) drawRocket(R);
        drawBloodParticles(R);

        // ceiling spikes + danger glow
        float cy0 = SY(WH);
        if (cy0 > -30) {
            float x0 = std::floor(camX / 40.f) * 40.f;
            for (float x = x0; x < camX + W + 40; x += 40.f) {
                float sx = x - camX;
                Color c{0.85f, 0.88f, 0.95f, 1};
                R.rect(sx + 2, cy0 - 40, 36, 40, {0.2f, 0.2f, 0.28f, 1});
                R.rect(sx + 2, cy0, 36, 5, c); R.rect(sx + 8, cy0 + 5, 24, 5, c);
                R.rect(sx + 14, cy0 + 10, 12, 5, c); R.rect(sx + 18, cy0 + 15, 4, 4, c);
            }
            R.rect(0, 0, W, std::max(0.f, cy0), {0.2f, 0.2f, 0.28f, 1});
        }
        float danger = std::clamp((pl.y + pl.h - (WH - 170.f)) / 170.f, 0.f, 1.f);
        if (danger > 0) R.quad(0, std::max(0.f, cy0), W, 170, {1.f, 0.1f, 0.1f, 0.5f * danger}, {1.f, 0.1f, 0.1f, 0.f});
        // lava
        float ly = SY(LAVA_Y) + std::sin(time * 4.f) * 3.f;
        if (ly < H) R.quad(0, ly - 14, W, H - ly + 14, {1.f, 0.45f, 0.1f, 0.95f}, {0.8f, 0.1f, 0.05f, 1});

        drawHUD(R);
        if (openingMessageTimer > 0) drawOpeningMessage(R);
        if (exitMessageTimer > 0) drawExitLockedMessage(R);
        if (rivalMessageTimer > 0) drawRivalMessage(R);
        if (over) {
            R.rect(0, 0, W, H, {0.6f, 0.05f, 0.05f, 0.45f});
            for (int i = 0; i < 5; i++) R.rect(W / 2 - 150 + i * 64, H / 2 - 20, 40, 40, {1, 1, 1, 0.9f});
        }
        if (arrived) R.rect(0, 0, W, H, {0.2f, 1.f, 0.4f, 0.15f});
        if (levelFlash > 0) R.rect(0, 0, W, H, {1, 1, 1, 0.25f * levelFlash});
        if (platformSelectMode) drawPlatformSelectionOverlay(R);
        if (settingsMenuOpen) drawSettingsMenu(R);
#ifdef __ANDROID__
        else drawMobileControls(R);
        drawMobileFps(R);
#endif
    }

private:
    static constexpr std::array<int, 6> FRAME_LIMIT_CHOICES{{30, 60, 120, 240, 480, 500}};
    static constexpr int SETTINGS_ROW_COUNT = 8;
    static constexpr float SETTINGS_PANEL_X = W * 0.5f - 350.f;
    static constexpr float SETTINGS_PANEL_Y = 76.f;
    static constexpr float SETTINGS_PANEL_WIDTH = 700.f;
    static constexpr float SETTINGS_PANEL_HEIGHT = 616.f;
    static constexpr float SETTINGS_ROWS_Y = 184.f;
    static constexpr float SETTINGS_ROW_HEIGHT = 48.f;
    static constexpr float SETTINGS_ROW_GAP = 6.f;

    Audio audio;
#ifdef __ANDROID__
    int fpsFrameCount = 0, displayedFps = 0;
    std::chrono::steady_clock::time_point fpsSampleStart = std::chrono::steady_clock::now();
#endif
    std::vector<ScreenResolution> displayResolutions;
    std::size_t displayResolutionIndex = 0;
    int settingsFrameLimit = 500;
    int settingsSelection = 0;
    int windowedX = 0, windowedY = 0, windowedWidth = 0, windowedHeight = 0;
    bool settingsMenuOpen = false, fullscreen = false;
    bool settingsUpHeld = false, settingsDownHeld = false;
    bool settingsLeftHeld = false, settingsRightHeld = false;
    bool left = false, right = false, jumpHeld = false, downHeld = false, rHeld = false, enterHeld = false, carHeld = false, fireHeld = false, flamethrowerHeld = false, netHeld = false, catapultHeld = false, platformPullHeld = false, bridgeHeld = false, rocketHeld = false, transformHeld = false, slowTimeHeld = false, selectionClickHeld = false, escapeHeld = false, volumeDownHeld = false, volumeUpHeld = false;
    bool jumpEdge = false, downEdge = false, rEdge = false, enterEdge = false, carEdge = false, fireEdge = false, flamethrowerEdge = false, netEdge = false, catapultEdge = false, platformPullEdge = false, bridgeEdge = false, rocketEdge = false, transformEdge = false, slowTimeEdge = false, selectionClickEdge = false, escapeEdge = false, volumeDownEdge = false, volumeUpEdge = false;
    void clearEdges() { jumpEdge = downEdge = rEdge = enterEdge = carEdge = fireEdge = flamethrowerEdge = netEdge = catapultEdge = platformPullEdge = bridgeEdge = rocketEdge = transformEdge = slowTimeEdge = selectionClickEdge = escapeEdge = volumeDownEdge = volumeUpEdge = false; levelCheatEdge = 0; }

    std::mt19937 rng{std::random_device{}()};
    float rf(float a, float b) { return a + (b - a) * (rng() / 4294967296.0f); }

    std::vector<Platform> plats;  // [0]=start island, [1]=destination, then PER per column
    std::vector<Jumper> jumpers;
    std::vector<Cloud> clouds;
    std::vector<BackgroundStar> backgroundStars;
    std::vector<CelestialBody> celestialBodies;
    std::vector<Hazard> hazards;
    std::vector<Fireball> flameShots;
    std::vector<EnemyProjectile> enemyProjectiles;
    std::vector<BloodParticle> bloodParticles;
    std::vector<FallingObject> fallingObjects;
    std::vector<BlastEffect> blastEffects;
    Actor pl;
    float worldW = 6000.f, camX = 0, camY = 0;
    float backdropWidth = W, backdropHeight = H;
    float coyote = 0, jbuf = 0, invuln = 0, arrivedTimer = 0;
    float health = MAX_PLAYER_HEALTH, damageSoundTimer = 0;
    float fallingSpawnTimer = 2.2f;
    float shieldTimer = 0, speedTimer = 0, jumpTimer = 0, parachuteTimer = 0, slowTimer = 0;
    float freezeTimer = 0, poisonTimer = 0, poisonTickTimer = 0;
    float carRideTime = 0, carStartX = 0, carStartY = 0, carTargetX = 0, carTargetY = 0;
    float rocketRideTime = 0, rocketStartX = 0, rocketStartY = 0, rocketTargetX = 0, rocketTargetY = 0;
    float ghostLifeTimer = 0, ghostX = 0, ghostY = 0;
    float fireX = 0, fireY = 0, fireTimer = 0, flamethrowerTimer = 0, flameShotCooldown = 0;
    float saberSlashTimer = 0, saberSlashCooldown = 0;
    float footstepTimer = 0;
    float netStartX = 0, netStartY = 0, netRideTime = 0, netRideDuration = 0;
    float catapultStartX = 0, catapultStartY = 0, catapultRideTime = 0, catapultRideDuration = 0;
    float platformPullStartX = 0, platformPullStartY = 0, platformPullEndX = 0, platformPullEndY = 0, platformPullTime = 0, platformPullDuration = 0;
    int airJumps = 0, maxAirJumps = 0, faceDir = 1, nSeg = 0;
    int fireDir = 1, flamethrowerDir = 1, netTargetPlatform = -1, catapultTargetPlatform = -1, platformPullTarget = -1;
    int checkpointPlatform = -1, carPlatformIndex = -1, rocketPlatformIndex = -1, prisonPlatformIndex = -1;
    float selectionCursorX = -1.f, selectionCursorY = -1.f;
    int numberKeysHeld = 0, levelCheatEdge = 0;
    float prologueTime = 0, openingMessageTimer = 0, exitMessageTimer = 0;
    float rivalAirHabit = 0.25f, rivalMessageTimer = 0, rivalSpawnTryTimer = 0;
    int rivalEncounters = 0;
    const char* rivalMessage = "";
    int prologuePage = 0;
    bool showPrologue = SHOW_PREQUEL;
    bool jumping = false, over = false, arrived = false, carUsed = false, carRiding = false, platformSelectMode = false;
    bool rocketUsed = false, rocketRiding = false;
    bool prisonGuardAlive = false, prisonerFreed = false;
    bool rivalSpawnedThisLevel = false;
    bool fireUsed = false, fireActive = false;
    bool flamethrowerUsed = false, flamethrowerActive = false;
    bool netUsed = false, netActive = false;
    bool catapultUsed = false, catapultActive = false;
    bool platformPullUsed = false, platformPullActive = false;
    bool bridgeUsed = false;
    bool platformTypeChangeUsed = false;
    bool slowTimeUsed = false;
    bool shadersEnabled = true;
    bool exitBlocked = false;
    float time = 0, worldTime = 0, slowTimeTimer = 0, levelElapsedTime = 0;
    float titleTimer = 0, scroll = 0, levelFlash = 0;
    int level = 1, lives = 3, score = 0, bonus = 0, totalCoins = 0;
    int levelKills = 0, levelScoreStart = 0;

    static constexpr float VOLUME_SLIDER_X = 1030.f;
    static constexpr float VOLUME_SLIDER_W = 150.f;
    static constexpr float SHADER_BUTTON_X = 1185.f;
    static constexpr float SHADER_BUTTON_Y = 76.f;
    static constexpr float SHADER_BUTTON_W = 112.f;
    static constexpr float SHADER_BUTTON_H = 28.f;
    float SY(float wy) const { return H - (wy - camY); }
    float riseSpeed() const { return std::min(105.f, 28.f + 6.f * level); }
    float incomingDamageScale() const { return 1.f + 0.025f * std::clamp(level - 1, 0, 12); }

    static const char* featureText(int lv) {
        switch (lv) {
            case 1: return "Prison escape | Coin trail + moving platforms";
            case 2: return "NEW: Fire Spitter | Checkpoints + springs";
            case 3: return "NEW: Armored Bulwark | Watch moving hazards";
            case 4: return "NEW: Skitter | Teleport platforms";
            case 5: return "NEW: Glider | Ice + double jump";
            case 6: return "NEW: Blinker | Conveyors";
            case 7: return "NEW: Frostling + Toxic Jumper | Blinking platforms";
            case 8: return "NEW: Alpha | Spikes ahead";
            case 9: return "NEW: Wraith + Gale Jumper | More moving platforms";
            case 10: return "NEW: Titan | More of everything";
            default: return "All Jumper species return, in greater numbers!";
        }
    }

    void newGame(int startingLevel = 1) {
        level = 1; lives = 3; bonus = 0; score = 0; totalCoins = 0; over = false;
        rivalAirHabit = 0.25f; rivalEncounters = 0; rivalMessageTimer = 0;
        rivalSpawnTryTimer = 0; rivalSpawnedThisLevel = false; rivalMessage = "";
        carUsed = false; carRiding = false; carPlatformIndex = -1;
        rocketUsed = false; rocketRiding = false; rocketPlatformIndex = -1;
        ghostLifeTimer = 0;
        fireUsed = false; fireActive = false; flameShots.clear();
        flamethrowerUsed = false; flamethrowerActive = false;
        netUsed = false; netActive = false; netTargetPlatform = -1;
        catapultUsed = false; catapultActive = false; catapultTargetPlatform = -1;
        platformPullUsed = false; platformPullActive = false; platformPullTarget = -1;
        bridgeUsed = false;
        platformTypeChangeUsed = false; platformSelectMode = false;
        slowTimeUsed = false;
        bloodParticles.clear();
        loadLevel(std::clamp(startingLevel, 1, 10));
    }

    int jumperTarget() const {
        return 50 + 4 * (std::max(1, level) - 1);
    }

    int requiredKillCount() const { return ENABLE_AIS ? std::max(5, (jumperTarget() + 3) / 4) : 0; }
    int requiredPointCount() const { return 800 + 200 * (std::clamp(level, 1, 12) - 1); }
    int currentLevelPoints() const { return std::max(0, bonus - levelScoreStart); }
    bool levelObjectivesMet() const {
        return (!ENABLE_AIS || levelKills >= requiredKillCount()) &&
               currentLevelPoints() >= requiredPointCount();
    }

    // ------------------------------------------------------------------ level setup
    void loadLevel(int lv) {
        level = lv;
        levelKills = 0;
        levelScoreStart = bonus;
        exitBlocked = false;
        exitMessageTimer = 0.f;
        slowTimeTimer = 0.f;
        worldTime = 0.f;
        levelElapsedTime = 0.f;
        fallingObjects.clear();
        blastEffects.clear();
        fallingSpawnTimer = 2.2f;
        audio.startMusic(level);
        arrived = false; invuln = 0; health = MAX_PLAYER_HEALTH; damageSoundTimer = 0;
        rivalSpawnedThisLevel = false; rivalSpawnTryTimer = 0; rivalMessageTimer = 0;
        scroll = 0; titleTimer = 9.f; levelFlash = 1.f;
        carRiding = false; carPlatformIndex = -1;
        rocketRiding = false; rocketPlatformIndex = -1;
        fireActive = false; flameShots.clear();
        flamethrowerActive = false;
        saberSlashTimer = saberSlashCooldown = 0.f;
        netActive = false; netTargetPlatform = -1;
        catapultActive = false; catapultTargetPlatform = -1;
        platformPullActive = false; platformPullTarget = -1;
        checkpointPlatform = -1;
        shieldTimer = speedTimer = jumpTimer = parachuteTimer = slowTimer = 0;
        freezeTimer = poisonTimer = poisonTickTimer = 0;
        maxAirJumps = (lv >= 5) ? 1 : 0;
        const float targetWorldWidth = lv == 1 ? 5000.f : std::min(16000.f, 5000.f + 1400.f * lv);
        nSeg = (int)((targetWorldWidth - 2 * ISLAND_W) / SEG_W);
        worldW = 2 * ISLAND_W + nSeg * SEG_W;
        backdropWidth = W + (worldW - W) * BACKGROUND_PARALLAX_X;
        backdropHeight = H + (WH - H) * BACKGROUND_PARALLAX_Y;
        float cloudSpanX = backdropWidth;
        float cloudSpanY = backdropHeight;
        std::mt19937 cloudRng(0xC10D5u + static_cast<unsigned>(lv) * 7919u);
        std::uniform_real_distribution<float> cloudX(0.f, cloudSpanX);
        std::uniform_real_distribution<float> cloudY(40.f, cloudSpanY - 40.f);
        std::uniform_real_distribution<float> cloudW(55.f, 115.f);
        std::uniform_real_distribution<float> cloudH(14.f, 28.f);
        std::uniform_real_distribution<float> cloudShape(0.f, 1.f);
        clouds.clear();
        int cloudCount = std::max(28, static_cast<int>(cloudSpanX / 85.f));
        clouds.reserve(cloudCount);
        for (int i = 0; i < cloudCount; i++)
            clouds.push_back({cloudX(cloudRng), cloudY(cloudRng), cloudW(cloudRng),
                              cloudH(cloudRng), cloudShape(cloudRng)});
        std::mt19937 starRng(0x57A25u + static_cast<unsigned>(lv) * 104729u);
        std::uniform_real_distribution<float> starX(0.f, W);
        std::uniform_real_distribution<float> starY(70.f, H - 30.f);
        std::uniform_real_distribution<float> starSize(1.f, 2.4f);
        backgroundStars.clear();
        backgroundStars.reserve(85);
        for (int i = 0; i < 85; i++)
            backgroundStars.push_back({starX(starRng), starY(starRng), starSize(starRng)});
        celestialBodies = {
            {backdropWidth * 0.13f, backdropHeight * 0.74f, 49.f, 0, true},
            {backdropWidth * 0.51f, backdropHeight * 0.66f, 34.f, 1, false},
            {backdropWidth * 0.88f, backdropHeight * 0.76f, 63.f, 2, true}
        };
        plats.assign(2 + nSeg * PER, Platform());
        Platform& s = plats[0];
        s.x = s.baseX = 0; s.y = s.oldY = SAFE_Y; s.w = ISLAND_W; s.fixed = true;
        Platform& d = plats[1];
        d.x = d.baseX = worldW - ISLAND_W; d.y = d.oldY = SAFE_Y; d.w = ISLAND_W; d.fixed = true;
        for (int sg = 0; sg < nSeg; sg++) {
            float y = WH - 50.f;
            for (int k = 0; k < PER; k++) {
                spawnPlatform(plats[2 + sg * PER + k], y, sg, k);
                y -= rf(60.f, 105.f);
            }
        }
        int prisonSeg = level == 1 ? std::max(0, nSeg - 2) : std::min(2, nSeg - 1);
        int prisonRow = PER / 2;
        prisonPlatformIndex = 2 + prisonSeg * PER + prisonRow;
        Platform& prison = plats[prisonPlatformIndex];
        float prisonY = prison.y;
        prison = Platform();
        prison.seg = prisonSeg; prison.t = P_PRISON; prison.fixed = true;
        prison.w = 280.f; prison.y = prison.oldY = prisonY;
        float prisonColumnX = ISLAND_W + prisonSeg * SEG_W;
        prison.x = prison.baseX = prisonColumnX + (SEG_W - prison.w) * 0.5f;
        prisonGuardAlive = ENABLE_AIS; prisonerFreed = false;
        hazards.clear();
        if (level >= 3) {
            for (int sg = 0; sg < nSeg; sg += 2) {
                Hazard h;
                h.baseX = ISLAND_W + sg * SEG_W + SEG_W * 0.5f;
                h.amp = SEG_W * 0.28f;
                h.speed = rf(0.7f, 1.3f);
                h.phase = rf(0.f, 2.f * PI_F);
                h.x = h.baseX;
                h.y = rf(320.f, WH - 300.f);
                hazards.push_back(h);
            }
        }
        pl = Actor();
        pl.x = 250.f; pl.y = SAFE_Y; pl.grounded = true; pl.ground = 0;
        faceDir = 1;
        jumpers.clear();
        enemyProjectiles.clear();
        const int jumperCount = ENABLE_AIS ? jumperTarget() : 0;
        const int worldJumperCount = jumperCount;
        std::vector<int> spawnSegments;
        spawnSegments.reserve(worldJumperCount);
        for (int k = 0; k < worldJumperCount; k++)
            spawnSegments.push_back(k % nSeg);
        std::shuffle(spawnSegments.begin(), spawnSegments.end(), rng);
        const int unlockedSpeciesCount = std::clamp(level + 2, 3, 12);
        std::vector<JumperSpecies> availableSpecies;
        availableSpecies.reserve(unlockedSpeciesCount + 2);
        for (int k = 0; k < unlockedSpeciesCount; k++)
            availableSpecies.push_back(static_cast<JumperSpecies>(k));
        if (level >= 7) availableSpecies.push_back(JumperSpecies::TOXIC);
        if (level >= 9) availableSpecies.push_back(JumperSpecies::GALE);
        std::vector<JumperSpecies> speciesPool;
        for (int k = 0; k < jumperCount; k++)
            speciesPool.push_back(availableSpecies[k % availableSpecies.size()]);
        std::shuffle(speciesPool.begin(), speciesPool.end(), rng);
        std::vector<int> occupiedSpawnPlatforms;
        for (int k = 0; k < worldJumperCount; k++) {
            const int segment = spawnSegments[k];
            std::vector<int> candidates;
            const int firstPlatform = 2 + segment * PER;
            for (int i = firstPlatform; i < firstPlatform + PER; i++) {
                const Platform& p = plats[i];
                if (jumperCanUsePlatform(p) &&
                    std::find(occupiedSpawnPlatforms.begin(), occupiedSpawnPlatforms.end(), i) == occupiedSpawnPlatforms.end())
                    candidates.push_back(i);
            }
            if (candidates.empty()) {
                for (int i = 2; i < static_cast<int>(plats.size()); i++) {
                    if (jumperCanUsePlatform(plats[i]) &&
                        std::find(occupiedSpawnPlatforms.begin(), occupiedSpawnPlatforms.end(), i) == occupiedSpawnPlatforms.end())
                        candidates.push_back(i);
                }
            }
            if (candidates.empty()) continue;
            const int platformIndex = candidates[rng() % candidates.size()];
            occupiedSpawnPlatforms.push_back(platformIndex);
            const Platform& platform = plats[platformIndex];
            Jumper j;
            j.seed = rf(0.f, 2.f * PI_F);
            j.species = speciesPool[k];
            if (j.species == JumperSpecies::BULWARK) {
                j.a.w = 38.f; j.a.h = 48.f; j.armor = 1;
            } else if (j.species == JumperSpecies::SKITTER) {
                j.a.w = 22.f; j.a.h = 32.f;
            } else if (j.species == JumperSpecies::ALPHA) {
                j.a.w = 36.f; j.a.h = 48.f; j.armor = 1;
            } else if (j.species == JumperSpecies::TITAN) {
                j.a.w = 46.f; j.a.h = 56.f; j.armor = 2;
            } else if (j.species == JumperSpecies::TOXIC) {
                j.a.w = 34.f; j.a.h = 44.f;
            } else if (j.species == JumperSpecies::GALE) {
                j.a.w = 38.f; j.a.h = 44.f;
            }
            j.a.x = platform.x + rf(j.a.w * 0.5f, platform.w - j.a.w * 0.5f);
            j.a.y = platform.y; j.a.grounded = true; j.a.ground = platformIndex;
            j.delay = rf(0.f, 1.1f);
            setJumperSpawnPoint(j);
            jumpers.push_back(j);
        }
        if (ENABLE_AIS) {
            Jumper guard;
            guard.guardian = true;
            guard.a.x = prison.x + prison.w * 0.5f;
            guard.a.y = prison.y; guard.a.grounded = true; guard.a.ground = prisonPlatformIndex;
            jumpers.push_back(guard);
        }
        camX = std::clamp(pl.x - W * 0.42f, 0.f, worldW - W);
        camY = std::clamp(pl.y - 330.f, 0.f, WH - H);
    }

    void spawnPlatform(Platform& p, float y, int sg, int row) {
        p = Platform();
        p.seg = sg;
        p.y = p.oldY = y;
        float x0 = ISLAND_W + sg * SEG_W;
        p.w = rf(110.f, std::max(90.f, 220.f - level * 7.f));
        p.x = p.baseX = x0 + rf(0.f, SEG_W - p.w);

        std::vector<PType> avail;
        if (level >= 2 || (level == 1 && sg > 0)) avail.push_back(P_BROKEN);
        if (level >= 2 || (level == 1 && sg > 0)) avail.push_back(P_SPRING);
        if (level >= 4) avail.push_back(P_TELEPORT);
        if (level >= 5) avail.push_back(P_ICE);
        if (level >= 6) avail.push_back(P_CONVEYOR);
        if (level >= 7) avail.push_back(P_BLINK);
        if (level >= 8) avail.push_back(P_SPIKE);
        if (level >= 2) avail.push_back(P_MOVING);
        if (sg > 0) avail.push_back(P_TILTING);

        PType t = P_NORMAL;
        const float specialPlatformChance = level == 1 ? 0.12f : std::min(0.6f, 0.15f + 0.05f * level);
        if (!avail.empty() && rf(0, 1) < specialPlatformChance) t = avail[rng() % avail.size()];
        int patternRow = (row + sg * 5) % PER;
        if (level == 1) {
            const bool movingPlatformBeat =
                (sg == 1 && patternRow == 15) ||
                (sg == 3 && patternRow == 10) ||
                (sg == nSeg - 2 && patternRow == 18);
            if (movingPlatformBeat) t = P_MOVING;
        }
        if (level == 2) {
            if (patternRow == 3) t = P_BROKEN;
            else if (patternRow == 10) t = P_SPRING;
            else if (patternRow == 17) t = P_MOVING;
        }
        if (level >= 4 && t != P_TELEPORT) {  // teleports like company
            int tele = 0;
            for (int s2 = std::max(0, sg - 3); s2 <= std::min(nSeg - 1, sg + 3); s2++)
                for (int k = 0; k < PER; k++) {
                    size_t id = 2 + (size_t)s2 * PER + k;
                    if (id < plats.size() && plats[id].t == P_TELEPORT && &plats[id] != &p) tele++;
                }
            if (tele < 2 && rf(0, 1) < 0.08f) t = P_TELEPORT;
        }
        if (level >= 2 && sg > 0 && sg % 3 == 2 && row == PER / 2) t = P_CHECKPOINT;
        p.t = t;
        switch (t) {
            case P_CONVEYOR: p.carry = (rf(0, 1) < 0.5f ? -1.f : 1.f) * rf(110.f, 170.f); break;
            case P_BLINK: p.phase = rf(0.f, 3.f); break;
            case P_MOVING: {
                p.amp = std::min(70.f, (SEG_W - p.w) * 0.5f);
                p.baseX = x0 + SEG_W * 0.5f - p.w * 0.5f;
                p.x = p.baseX;
                p.spd = rf(0.9f, 1.6f); p.phase = rf(0.f, 2 * PI_F);
            } break;
            default: break;
        }
        p.coin = (t != P_SPIKE && rf(0, 1) < 0.30f);
        if (level == 1 && sg == 0) p.coin = row >= PER - 5;
        const float powerupChance = level == 1 ? 0.035f : 0.055f;
        if (t != P_SPIKE && t != P_BROKEN && rf(0, 1) < powerupChance) {
            p.power = level == 1 ? POWER_HEALTH : static_cast<PowerType>(1 + rng() % 5);
            p.coin = false;
        }
    }

    void updatePowerupTimers(float dt) {
        shieldTimer = std::max(0.f, shieldTimer - dt);
        speedTimer = std::max(0.f, speedTimer - dt);
        jumpTimer = std::max(0.f, jumpTimer - dt);
        parachuteTimer = std::max(0.f, parachuteTimer - dt);
        ghostLifeTimer = std::max(0.f, ghostLifeTimer - dt);
        slowTimer = std::max(0.f, slowTimer - dt);
        freezeTimer = std::max(0.f, freezeTimer - dt);
        if (poisonTimer > 0.f) {
            poisonTickTimer -= dt;
            poisonTimer = std::max(0.f, poisonTimer - dt);
            if (poisonTickTimer <= 0.f && poisonTimer > 0.f) {
                poisonTickTimer = 0.72f;
                applyPoisonDamage();
            }
            if (poisonTimer <= 0.f) poisonTickTimer = 0.f;
        }
    }

    void updateGhost(float dt) {
        if (ghostLifeTimer <= 0) return;
        float targetX = pl.x - faceDir * 42.f;
        float targetY = pl.y + 8.f + std::sin(time * 4.f) * 7.f;
        float k = 1.f - std::exp(-9.f * dt);
        ghostX += (targetX - ghostX) * k;
        ghostY += (targetY - ghostY) * k;
    }

    void updateHazards(float dt) {
        float rise = riseSpeed();
        for (Hazard& h : hazards) {
            h.x = h.baseX + std::sin(worldTime * h.speed + h.phase) * h.amp;
            h.y += rise * dt;
            if (h.y > WH + 60.f) h.y = 120.f + rf(0.f, 220.f);
        }
    }

    void spawnFallingObject() {
        if (fallingObjects.size() >= 12) return;
        FallingObject object;
        object.x = std::clamp(pl.x + rf(-W * 0.45f, W * 0.45f), 24.f, worldW - 24.f);
        object.y = std::min(WH - 70.f, camY + H + rf(40.f, 110.f));
        object.vx = rf(-55.f, 55.f);
        object.vy = -rf(15.f, 65.f);
        object.spin = rf(0.f, 2.f * PI_F);
        if (rf(0.f, 1.f) < 0.38f) {
            object.type = FallingObjectType::BOMB;
            object.size = 22.f;
            object.fuse = 1.15f;
            object.lifetime = 9.f;
        } else {
            object.type = FallingObjectType::POWERUP;
            object.power = static_cast<PowerType>(1 + rng() % 5);
            object.size = 24.f;
            object.lifetime = 16.f;
        }
        fallingObjects.push_back(object);
    }

    void spawnBlastParticles(float x, float y) {
        constexpr Color shades[] = {
            {1.f, 0.22f, 0.035f, 1.f},
            {1.f, 0.62f, 0.08f, 1.f},
            {0.72f, 0.08f, 0.025f, 1.f}
        };
        for (int i = 0; i < 20 && bloodParticles.size() < 180; i++) {
            const float angle = rf(0.f, 2.f * PI_F);
            const float speed = rf(100.f, 430.f);
            const float maxLife = rf(0.25f, 0.58f);
            bloodParticles.push_back({
                x, y, std::cos(angle) * speed, std::sin(angle) * speed,
                maxLife, maxLife, rf(3.f, 7.f), shades[rng() % 3]
            });
        }
    }

    void explodeFallingBomb(const FallingObject& object, bool canDamagePlayer) {
        constexpr float blastRadius = 112.f;
        blastEffects.push_back({object.x, object.y, blastRadius, 0.38f});
        spawnBlastParticles(object.x, object.y);
        if (!canDamagePlayer || over || arrived) return;

        const float dx = pl.x - object.x;
        const float dy = pl.y + pl.h * 0.5f - object.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance > blastRadius || invuln > 0.f) return;
        if (shieldTimer > 0.f) {
            hitPlayer();
            return;
        }

        const float damage = 40.f * (1.f - 0.3f * distance / blastRadius);
        health = std::max(0.f, health - damage * incomingDamageScale());
        pl.vx = (dx >= 0.f ? 1.f : -1.f) * 360.f;
        pl.vy = std::max(pl.vy, 360.f);
        pl.grounded = false;
        pl.ground = -1;
        if (damageSoundTimer <= 0.f) {
            audio.play(SoundEffect::Damage);
            damageSoundTimer = 0.55f;
        }
        spawnBloodBurst(health <= 0.f ? 14 : 8);
        if (health <= 0.f) loseLife();
    }

    void collectPowerup(PowerType power) {
        if (power == POWER_NONE) return;
        audio.play(SoundEffect::Powerup);
        if (power == POWER_SHIELD) shieldTimer = std::max(shieldTimer, 10.f);
        else if (power == POWER_SPEED) speedTimer = std::max(speedTimer, 8.f);
        else if (power == POWER_JUMP) jumpTimer = std::max(jumpTimer, 8.f);
        else if (power == POWER_PARACHUTE) parachuteTimer = std::max(parachuteTimer, 8.f);
        else if (power == POWER_HEALTH) health = std::min(MAX_PLAYER_HEALTH, health + 30.f);
        bonus += 50;
    }

    void updateFallingObjects(float dt, bool collideWithPlayer) {
        if (dt <= 0.f) return;
        fallingSpawnTimer -= dt;
        if (fallingSpawnTimer <= 0.f && !over && !arrived) {
            spawnFallingObject();
            const float interval = std::max(2.6f, rf(4.8f, 7.2f) - level * 0.2f);
            fallingSpawnTimer += interval;
        }

        for (std::size_t i = 0; i < blastEffects.size();) {
            blastEffects[i].lifetime -= dt;
            if (blastEffects[i].lifetime <= 0.f) {
                blastEffects.erase(blastEffects.begin() + i);
                continue;
            }
            ++i;
        }

        for (std::size_t i = 0; i < fallingObjects.size();) {
            FallingObject& object = fallingObjects[i];
            object.lifetime -= dt;
            if (object.lifetime <= 0.f) {
                fallingObjects.erase(fallingObjects.begin() + i);
                continue;
            }

            if (object.landed && object.ground >= 0 &&
                object.ground < static_cast<int>(plats.size()) &&
                plats[object.ground].solid) {
                const Platform& platform = plats[object.ground];
                object.x = platform.x + object.platformOffsetX;
                object.y = platformSurfaceY(platform, object.x) + object.size * 0.5f;
            } else {
                object.landed = false;
                object.ground = -1;
                const float previousY = object.y;
                object.vy -= 520.f * dt;
                object.vx *= std::exp(-0.45f * dt);
                object.x += object.vx * dt;
                object.y += object.vy * dt;
                object.spin += dt * (object.vx >= 0.f ? 2.2f : -2.2f);
                object.x = std::clamp(object.x, object.size * 0.5f, worldW - object.size * 0.5f);

                if (object.vy <= 0.f) {
                    for (int platformIndex = 0; platformIndex < static_cast<int>(plats.size()); platformIndex++) {
                        const Platform& platform = plats[platformIndex];
                        if (!platform.solid ||
                            object.x + object.size * 0.35f <= platform.x ||
                            object.x - object.size * 0.35f >= platform.x + platform.w)
                            continue;
                        const float oldSurface = platformSurfaceY(platform, object.x, true);
                        const float surface = platformSurfaceY(platform, object.x);
                        if (previousY - object.size * 0.5f >= oldSurface - 1.f &&
                            object.y - object.size * 0.5f <= surface) {
                            object.y = surface + object.size * 0.5f;
                            object.vy = 0.f;
                            object.vx = 0.f;
                            object.landed = true;
                            object.ground = platformIndex;
                            object.platformOffsetX = object.x - platform.x;
                            break;
                        }
                    }
                }
            }

            if (object.y < LAVA_Y) {
                if (object.type == FallingObjectType::BOMB)
                    explodeFallingBomb(object, false);
                fallingObjects.erase(fallingObjects.begin() + i);
                continue;
            }

            const bool touchingPlayer = collideWithPlayer &&
                std::fabs(pl.x - object.x) < pl.w * 0.5f + object.size * 0.5f &&
                std::fabs(pl.y + pl.h * 0.5f - object.y) < pl.h * 0.5f + object.size * 0.5f;
            if (touchingPlayer && object.type == FallingObjectType::POWERUP) {
                collectPowerup(object.power);
                fallingObjects.erase(fallingObjects.begin() + i);
                continue;
            }
            if (touchingPlayer && object.type == FallingObjectType::BOMB) {
                explodeFallingBomb(object, collideWithPlayer);
                fallingObjects.erase(fallingObjects.begin() + i);
                continue;
            }
            if (object.type == FallingObjectType::BOMB && object.landed) {
                object.fuse -= dt;
                if (object.fuse <= 0.f) {
                    explodeFallingBomb(object, collideWithPlayer);
                    fallingObjects.erase(fallingObjects.begin() + i);
                    continue;
                }
            }
            ++i;
        }
    }

    void updatePlatforms(float dt) {
        float rise = riseSpeed();
        scroll += rise * dt;
        for (auto& p : plats) {
            p.oldY = p.y;
            p.oldTilt = p.tilt;
            p.dx = 0;
            p.tcool -= dt; p.flash -= dt;
            if (p.t == P_BRIDGE) {
                p.y += rise * dt;
                p.timer -= dt;
                p.alpha = p.timer > 2.f || std::fmod(std::max(0.f, p.timer) * 8.f, 1.f) < 0.5f ? 1.f : 0.35f;
                if (p.timer <= 0) p.solid = false;
                continue;
            }
            if (p.fixed || (catapultActive && catapultTargetPlatform >= 0 &&
                            catapultTargetPlatform < static_cast<int>(plats.size()) &&
                            &p == &plats[catapultTargetPlatform]) ||
                (platformPullActive && platformPullTarget >= 0 &&
                 platformPullTarget < static_cast<int>(plats.size()) &&
                 &p == &plats[platformPullTarget])) continue;
            p.y += rise * dt;
            switch (p.t) {
                case P_MOVING: {
                    float nx = p.baseX + std::sin(worldTime * p.spd + p.phase) * p.amp;
                    p.dx = nx - p.x; p.x = nx;
                } break;
                case P_TILTING:
                    p.tiltVelocity += (-26.f * p.tilt - 10.f * p.tiltVelocity) * dt;
                    p.tiltVelocity = std::clamp(p.tiltVelocity, -4.f, 4.f);
                    p.tilt = std::clamp(p.tilt + p.tiltVelocity * dt, -0.48f, 0.48f);
                    break;
                case P_BROKEN:
                    if (p.state == 0) { if (p.stood) { p.state = 1; p.timer = 0.35f; } }
                    else if (p.state == 1) { p.timer -= dt; if (p.timer <= 0) { p.state = 2; p.timer = 0; p.solid = false; } }
                    else p.timer += dt;
                    break;
                case P_BLINK: {
                    float c = std::fmod(worldTime + p.phase, 3.2f);
                    p.solid = c < 2.2f;
                    p.alpha = p.solid ? ((c > 1.7f && std::fmod(c, 0.16f) < 0.08f) ? 0.45f : 1.f) : 0.15f;
                } break;
                default: break;
            }
            p.stood = false;
        }
        // platforms that reach the top start again from the bottom of their column
        for (size_t i = 2; i < plats.size(); i++) {
            Platform& p = plats[i];
            if (p.t == P_BRIDGE) continue;
            if (p.y > WH + 30.f) {
                size_t base = 2 + (size_t)p.seg * PER;
                float lowest = 1e9f;
                for (size_t k = base; k < base + PER; k++) if (k != i) lowest = std::min(lowest, plats[k].y);
                spawnPlatform(p, lowest - rf(60.f, 105.f), p.seg, (int)(i - base));
            }
        }
    }

    // ------------------------------------------------------------------ physics
    float platformSurfaceY(const Platform& p, float x, bool previous = false) const {
        if (p.t != P_TILTING) return previous ? p.oldY : p.y;
        const float centerY = previous ? p.oldY : p.y;
        const float angle = previous ? p.oldTilt : p.tilt;
        return centerY + std::sin(angle) * (x - (p.x + p.w * 0.5f));
    }

    void physics(Actor& a, float dt, bool& bounced) {
        const bool wasGrounded = a.grounded;
        const float previousX = a.x;
        if (a.grounded && a.ground >= 0) {
            const Platform& p = plats[a.ground];
            a.x += p.dx + p.carry * dt;
            a.y = platformSurfaceY(p, a.x);
        }
        float prevBottom = a.y;
        bool parachuteOpen = &a == &pl && parachuteTimer > 0 && a.vy < 0;
        float maxFallSpeed = parachuteOpen ? PARACHUTE_FALL_SPEED : 1400.f;
        if (parachuteOpen && a.vy < -maxFallSpeed) a.vy = -maxFallSpeed;
        a.vy -= (parachuteOpen ? G * 0.22f : G) * dt;
        if (a.vy < -maxFallSpeed) a.vy = -maxFallSpeed;
        a.x += a.vx * dt;
        a.y += a.vy * dt;
        a.x = std::clamp(a.x, a.w * 0.5f, worldW - a.w * 0.5f);
        if (a.drop > 0) a.drop -= dt;
        a.grounded = false; a.ground = -1;
        if (a.vy <= 0 && a.drop <= 0) {
            int bi = -1; float bt = -1e9f;
            for (int i = 0; i < (int)plats.size(); i++) {
                const Platform& p = plats[i];
                if (!p.solid) continue;
                if (a.x + a.w * 0.4f > p.x && a.x - a.w * 0.4f < p.x + p.w) {
                    const float oldSurface = platformSurfaceY(p, previousX, true);
                    const float surface = platformSurfaceY(p, a.x);
                    if (prevBottom >= oldSurface - 1.f && a.y <= surface && surface > bt) {
                        bt = surface;
                        bi = i;
                    }
                }
            }
            if (bi >= 0) {
                a.y = bt; a.vy = 0; a.grounded = true; a.ground = bi;
                plats[bi].stood = true;
                if (!wasGrounded && &a == &pl && plats[bi].t == P_TILTING) {
                    Platform& p = plats[bi];
                    const float offset = std::clamp((a.x - (p.x + p.w * 0.5f)) / (p.w * 0.5f), -1.f, 1.f);
                    p.tiltVelocity = std::clamp(p.tiltVelocity - offset * 4.f -
                                                std::clamp(a.vx / 700.f, -1.f, 1.f) * 0.6f,
                                                -4.f, 4.f);
                }
                if (plats[bi].t == P_SPRING) {
                    if (&a == &pl) audio.play(SoundEffect::Spring);
                    a.vy = SPRING_V * ((&a == &pl && jumpTimer > 0) ? 1.25f : 1.f);
                    a.grounded = false; a.ground = -1; bounced = true;
                    plats[bi].flash = 0.25f;
                }
            }
        }
    }

    static float approach(float v, float target, float d) {
        return v < target ? std::min(v + d, target) : std::max(v - d, target);
    }

    void tryTeleport(Actor& a, int idx) {
        Platform& src = plats[idx];
        if (src.tcool > 0) return;
        std::vector<int> c;
        for (int i = 2; i < (int)plats.size(); i++) {
            const Platform& q = plats[i];
            if (i != idx && q.t == P_TELEPORT && q.solid && q.tcool <= 0 && q.y > 80.f && q.y < WH - 260.f &&
                std::fabs(q.x - src.x) < 2000.f && std::fabs(q.x - src.x) > 250.f) c.push_back(i);
        }
        if (c.empty()) return;
        int d = c[rng() % c.size()];
        Platform& dst = plats[d];
        a.x = dst.x + dst.w * 0.5f; a.y = dst.y; a.vy = 0; a.vx = 0;
        a.grounded = true; a.ground = d;
        src.tcool = dst.tcool = 1.0f;
        src.flash = dst.flash = 0.4f;
        if (&a == &pl) audio.play(SoundEffect::Teleport);
    }

    void updatePlayer(float dt) {
        if (carRiding) {
            updateSpacecar(dt);
            return;
        }
        if (rocketRiding) {
            updateRocket(dt);
            return;
        }
        if (netActive) {
            updateNetGrapple(dt);
            return;
        }
        if (catapultActive) {
            updateCatapult(dt);
            return;
        }
        if (carEdge && !carUsed && !arrived && !over) {
            summonSpacecar();
            if (carRiding) {
                updateSpacecar(dt);
                return;
            }
        }
        if (rocketEdge && !rocketUsed && !arrived && !over) {
            launchRocket();
            if (rocketRiding) {
                updateRocket(dt);
                return;
            }
        }

        float in = (right ? 1.f : 0.f) - (left ? 1.f : 0.f);
        if (in != 0) faceDir = in > 0 ? 1 : -1;
        if (catapultEdge && !catapultUsed && !arrived && !over && startCatapult()) {
            updateCatapult(dt);
            return;
        }
        if (platformPullEdge && !platformPullUsed && !arrived && !over) startPlatformPull();
        if (bridgeEdge && !bridgeUsed && !arrived && !over) createTemporaryBridge();
        if (fireEdge && !fireUsed && !arrived && !over) {
            fireUsed = true; fireActive = true; fireTimer = 1.8f;
            fireDir = faceDir;
            fireX = pl.x + fireDir * (pl.w * 0.5f + 12.f);
            fireY = pl.y + pl.h * 0.55f;
            audio.play(SoundEffect::FireShot);
        }
        if (flamethrowerEdge && !flamethrowerUsed && !arrived && !over) {
            flamethrowerUsed = true; flamethrowerActive = true;
            flamethrowerTimer = 4.f; flameShotCooldown = 0;
            flamethrowerDir = faceDir;
            audio.play(SoundEffect::Flamethrower);
        }
        if (netEdge && !netUsed && !arrived && !over && startNetGrapple()) {
            updateNetGrapple(dt);
            return;
        }
        bool ice = pl.grounded && pl.ground >= 0 && plats[pl.ground].t == P_ICE;
        float speedScale = (speedTimer > 0 ? 1.45f : 1.f) * (slowTimer > 0 ? 0.62f : 1.f);
        float maxSpeed = P_SPEED * speedScale;
        float acc = pl.grounded ? (ice ? 320.f : 3400.f) : 2400.f;
        if (freezeTimer > 0.f) pl.vx = 0.f;
        else pl.vx = approach(pl.vx, in * maxSpeed, acc * speedScale * dt);

        if (pl.grounded) { coyote = 0.10f; airJumps = maxAirJumps; jumping = false; }
        else coyote -= dt;
        if (jumpEdge && freezeTimer <= 0.f) jbuf = 0.10f; else jbuf -= dt;

        if (downEdge && pl.grounded && freezeTimer <= 0.f) {
            pl.drop = 0.25f; pl.grounded = false; pl.ground = -1; coyote = 0;
            audio.play(SoundEffect::Drop);
        }
        if (freezeTimer <= 0.f && jbuf > 0 && coyote > 0) {
            pl.vy = JUMP_V * (jumpTimer > 0 ? 1.24f : 1.f); coyote = 0; jbuf = 0; jumping = true;
            pl.grounded = false; pl.ground = -1;
            audio.play(SoundEffect::Jump);
        } else if (freezeTimer <= 0.f && jumpEdge && coyote <= 0 && airJumps > 0) {
            pl.vy = JUMP_V * (jumpTimer > 0 ? 1.24f : 0.92f); airJumps--; jumping = true;
            audio.play(SoundEffect::Jump);
        }
        if (!jumpHeld && jumping && pl.vy > 330.f) pl.vy = 330.f;

        bool wasG = pl.grounded, bounced = false;
        if (pl.grounded && in != 0) {
            footstepTimer -= dt;
            if (footstepTimer <= 0) {
                audio.play(SoundEffect::Footstep);
                footstepTimer = 0.34f;
            }
        } else {
            footstepTimer = 0;
        }
        physics(pl, dt, bounced);
        if (bounced) jumping = false;
        if (!wasG && pl.grounded) audio.play(SoundEffect::Land);

        if (pl.grounded && pl.ground >= 0) {
            Platform& p = plats[pl.ground];
            if (p.t == P_CHECKPOINT && checkpointPlatform != pl.ground) {
                checkpointPlatform = pl.ground;
                p.fixed = true;
                bonus += 150;
                audio.play(SoundEffect::Checkpoint);
            }
            if (p.t == P_TELEPORT && !wasG) tryTeleport(pl, pl.ground);
            if (p.t == P_SPIKE && applyContactDamage(SPIKE_DAMAGE_RATE, dt)) return;
        }
        if (pl.y + pl.h > CEIL_Y) { hitPlayer(true); return; }
        if (pl.y < LAVA_Y) { hitPlayer(true); return; }
    }

    bool selectablePlatform(int index) const {
        if (index < 2 || index >= static_cast<int>(plats.size())) return false;
        const Platform& p = plats[index];
        float alpha = p.t == P_BROKEN && p.state == 2 ? std::max(0.f, 1.f - p.timer * 1.6f) : p.alpha;
        return alpha > 0.1f && p.t != P_CAR_PLATFORM && p.t != P_PRISON && p.t != P_CHECKPOINT && p.t != P_BRIDGE;
    }

    int hoveredPlatformIndex() const {
        for (int i = static_cast<int>(plats.size()) - 1; i >= 2; i--) {
            if (!selectablePlatform(i)) continue;
            const Platform& p = plats[i];
            float sx = p.x - camX, sy = SY(p.y);
            float platformHeight = 6.f + (p.fixed ? 40.f : 12.f);
            if (selectionCursorX >= sx && selectionCursorX <= sx + p.w &&
                selectionCursorY >= sy && selectionCursorY <= sy + platformHeight) return i;
        }
        return -1;
    }

    bool randomizeSelectedPlatform() {
        int index = hoveredPlatformIndex();
        if (index < 0) return false;
        Platform& p = plats[index];
        std::vector<PType> types{P_NORMAL, P_BROKEN, P_SPRING, P_ICE, P_CONVEYOR, P_BLINK, P_SPIKE, P_MOVING, P_TILTING};
        bool hasOtherTeleporter = false;
        for (int i = 2; i < static_cast<int>(plats.size()); i++)
            if (i != index && plats[i].t == P_TELEPORT && plats[i].solid) hasOtherTeleporter = true;
        if (hasOtherTeleporter) types.push_back(P_TELEPORT);
        types.erase(std::remove(types.begin(), types.end(), p.t), types.end());
        if (types.empty()) return false;

        p.t = types[rng() % types.size()];
        p.solid = true; p.stood = false;
        p.state = 0; p.timer = 0; p.tcool = 0; p.flash = 0; p.alpha = 1.f;
        p.tilt = p.oldTilt = p.tiltVelocity = 0.f;
        p.carry = 0; p.amp = 0; p.spd = 1.f; p.phase = 0; p.dx = 0;
        switch (p.t) {
            case P_CONVEYOR: p.carry = (rf(0.f, 1.f) < 0.5f ? -1.f : 1.f) * rf(110.f, 170.f); break;
            case P_BLINK: p.phase = rf(0.f, 3.f); break;
            case P_MOVING: {
                float x0 = ISLAND_W + p.seg * SEG_W;
                p.amp = std::min(70.f, (SEG_W - p.w) * 0.5f);
                p.baseX = x0 + SEG_W * 0.5f - p.w * 0.5f;
                p.x = p.baseX;
                p.spd = rf(0.9f, 1.6f); p.phase = rf(0.f, 2 * PI_F);
            } break;
            default: break;
        }
        platformTypeChangeUsed = true;
        audio.play(SoundEffect::PlatformTypeChange);
        return true;
    }

    void drawPlatformSelectionOverlay(Renderer& R) const {
        R.rect(0, 0, W, H, {0.015f, 0.02f, 0.06f, 0.55f});
        int index = hoveredPlatformIndex();
        if (index < 0) return;
        const Platform& p = plats[index];
        float sx = p.x - camX, sy = SY(p.y);
        float platformHeight = 6.f + (p.fixed ? 40.f : 12.f);
        Color highlight{1.f, 0.9f, 0.25f, 1.f};
        R.rect(sx - 3, sy - 3, p.w + 6, 3, highlight);
        R.rect(sx - 3, sy + platformHeight, p.w + 6, 3, highlight);
        R.rect(sx - 3, sy, 3, platformHeight, highlight);
        R.rect(sx + p.w, sy, 3, platformHeight, highlight);
    }

    void summonSpacecar() {
        constexpr float platformWidth = 180.f;
        constexpr float travelDistance = 2400.f;
        const float targetX = std::min(pl.x + travelDistance, worldW - platformWidth * 0.5f);
        if (targetX < pl.x + 150.f) return;

        Platform landing;
        landing.x = landing.baseX = targetX - platformWidth * 0.5f;
        landing.y = landing.oldY = std::clamp(pl.y, SAFE_Y + 80.f, WH - 420.f);
        landing.w = platformWidth;
        landing.t = P_CAR_PLATFORM;
        landing.fixed = true;
        plats.push_back(landing);

        carPlatformIndex = static_cast<int>(plats.size()) - 1;
        carStartX = pl.x; carStartY = pl.y;
        carTargetX = targetX; carTargetY = landing.y;
        carRideTime = 0;
        carUsed = true; carRiding = true;
        pl.vx = pl.vy = 0;
        pl.grounded = false; pl.ground = -1;
        audio.play(SoundEffect::Spacecar);
    }

    void updateSpacecar(float dt) {
        constexpr float duration = 3.f;
        carRideTime = std::min(carRideTime + dt, duration);
        float t = carRideTime / duration;
        float eased = t * t * (3.f - 2.f * t);
        float arc = std::min(180.f, std::max(0.f, WH - std::max(carStartY, carTargetY) - pl.h - 100.f));
        pl.x = carStartX + (carTargetX - carStartX) * eased;
        pl.y = carStartY + (carTargetY - carStartY) * eased + std::sin(t * PI_F) * arc;
        if (carRideTime >= duration) {
            pl.x = carTargetX; pl.y = carTargetY;
            pl.vx = pl.vy = 0;
            pl.grounded = true; pl.ground = carPlatformIndex; pl.drop = 0;
            coyote = 0.10f; airJumps = maxAirJumps; jumping = false;
            carRiding = false;
            invuln = std::max(invuln, 1.5f);
        }
    }

    void launchRocket() {
        constexpr float platformWidth = 180.f;
        constexpr float travelDistance = 2400.f;
        const float targetX = std::min(pl.x + travelDistance, worldW - platformWidth * 0.5f);
        if (targetX < pl.x + 150.f) return;

        Platform landing;
        landing.x = landing.baseX = targetX - platformWidth * 0.5f;
        landing.y = landing.oldY = std::clamp(pl.y, SAFE_Y + 80.f, WH - 420.f);
        landing.w = platformWidth;
        landing.t = P_CAR_PLATFORM;
        landing.fixed = true;
        plats.push_back(landing);

        rocketPlatformIndex = static_cast<int>(plats.size()) - 1;
        rocketStartX = pl.x; rocketStartY = pl.y;
        rocketTargetX = targetX; rocketTargetY = landing.y;
        rocketRideTime = 0;
        rocketUsed = true; rocketRiding = true;
        pl.vx = pl.vy = 0;
        pl.grounded = false; pl.ground = -1;
        audio.play(SoundEffect::Rocket);
    }

    void updateRocket(float dt) {
        constexpr float duration = 3.f;
        if (rocketPlatformIndex < 0 || rocketPlatformIndex >= static_cast<int>(plats.size())) {
            rocketRiding = false;
            return;
        }
        rocketRideTime = std::min(rocketRideTime + dt, duration);
        float t = rocketRideTime / duration;
        float eased = t * t * (3.f - 2.f * t);
        float arc = std::min(180.f, std::max(0.f, WH - std::max(rocketStartY, rocketTargetY) - pl.h - 100.f));
        pl.x = rocketStartX + (rocketTargetX - rocketStartX) * eased;
        pl.y = rocketStartY + (rocketTargetY - rocketStartY) * eased + std::sin(t * PI_F) * arc;
        if (rocketRideTime >= duration) {
            pl.x = rocketTargetX; pl.y = rocketTargetY;
            pl.vx = pl.vy = 0;
            pl.grounded = true; pl.ground = rocketPlatformIndex; pl.drop = 0;
            coyote = 0.10f; airJumps = maxAirJumps; jumping = false;
            rocketRiding = false;
        }
    }

    bool startNetGrapple() {
        int best = -1;
        float bestCost = 1e9f;
        for (int i = 2; i < static_cast<int>(plats.size()); i++) {
            const Platform& p = plats[i];
            if (!p.solid || (p.t != P_NORMAL && p.t != P_CAR_PLATFORM)) continue;
            float dx = p.x + p.w * 0.5f - pl.x;
            float dy = p.y - pl.y;
            if (dx * faceDir < 160.f || std::fabs(dx) > 1400.f || dy < -240.f || dy > 620.f) continue;
            float cost = std::fabs(dx) + std::fabs(dy) * 0.55f;
            if (cost < bestCost) { bestCost = cost; best = i; }
        }
        if (best < 0) return false;

        const Platform& target = plats[best];
        netTargetPlatform = best;
        netStartX = pl.x; netStartY = pl.y;
        netRideTime = 0;
        netRideDuration = std::clamp(std::hypot(target.x + target.w * 0.5f - pl.x, target.y - pl.y) / 900.f, 0.65f, 1.7f);
        netUsed = true; netActive = true;
        pl.vx = pl.vy = 0;
        pl.grounded = false; pl.ground = -1;
        audio.play(SoundEffect::NetGrapple);
        return true;
    }

    void updateNetGrapple(float dt) {
        if (netTargetPlatform < 0 || netTargetPlatform >= static_cast<int>(plats.size())) {
            netActive = false;
            return;
        }
        const Platform& target = plats[netTargetPlatform];
        netRideTime = std::min(netRideTime + dt, netRideDuration);
        float t = netRideTime / netRideDuration;
        float eased = t * t * (3.f - 2.f * t);
        float targetX = target.x + target.w * 0.5f;
        pl.x = netStartX + (targetX - netStartX) * eased;
        pl.y = netStartY + (target.y - netStartY) * eased + std::sin(t * PI_F) * 70.f;
        if (netRideTime >= netRideDuration) {
            pl.x = targetX; pl.y = target.y;
            pl.vx = pl.vy = 0;
            pl.grounded = true; pl.ground = netTargetPlatform; pl.drop = 0;
            coyote = 0.10f; airJumps = maxAirJumps; jumping = false;
            netActive = false; netTargetPlatform = -1;
        }
    }

    bool startPlatformPull() {
        int best = -1;
        float bestCost = 1e9f;
        for (int i = 2; i < static_cast<int>(plats.size()); i++) {
            const Platform& p = plats[i];
            if (!p.solid || p.fixed || p.t != P_NORMAL || i == pl.ground) continue;
            float dx = p.x + p.w * 0.5f - pl.x;
            float dy = p.y - pl.y;
            if (dx * faceDir < 200.f || std::fabs(dx) > 1600.f || dy < -500.f || dy > 550.f) continue;
            float cost = std::fabs(dx) + std::fabs(dy) * 0.45f;
            if (cost < bestCost) { bestCost = cost; best = i; }
        }
        if (best < 0) return false;

        Platform& target = plats[best];
        platformPullTarget = best;
        platformPullStartX = target.x; platformPullStartY = target.y;
        float targetCenterX = pl.x + faceDir * (pl.w * 0.5f + target.w * 0.5f + 65.f);
        targetCenterX = std::clamp(targetCenterX, target.w * 0.5f, worldW - target.w * 0.5f);
        platformPullEndX = targetCenterX - target.w * 0.5f;
        platformPullEndY = std::clamp(pl.y - 60.f, LAVA_Y + 100.f, WH - 300.f);
        float distance = std::hypot(platformPullEndX - platformPullStartX, platformPullEndY - platformPullStartY);
        platformPullTime = 0;
        platformPullDuration = std::clamp(distance / 700.f, 0.8f, 2.4f);
        platformPullUsed = true; platformPullActive = true;
        audio.play(SoundEffect::PlatformPull);
        return true;
    }

    bool createTemporaryBridge() {
        if (!pl.grounded || pl.ground < 0 || pl.ground >= static_cast<int>(plats.size())) return false;
        const Platform& start = plats[pl.ground];
        if (!start.solid) return false;

        int best = -1;
        float bestCost = 1e9f;
        float startEdge = faceDir > 0 ? start.x + start.w : start.x;
        for (int i = 2; i < static_cast<int>(plats.size()); i++) {
            if (i == pl.ground) continue;
            const Platform& p = plats[i];
            if (!p.solid || p.t != P_NORMAL) continue;
            float gap = faceDir > 0 ? p.x - startEdge : startEdge - (p.x + p.w);
            float heightDifference = std::fabs(p.y - start.y);
            if (gap < 80.f || gap > 1200.f || heightDifference > 55.f) continue;
            float cost = gap + heightDifference * 1.5f;
            if (cost < bestCost) { bestCost = cost; best = i; }
        }
        if (best < 0) return false;

        const Platform& target = plats[best];
        float targetEdge = faceDir > 0 ? target.x : target.x + target.w;
        Platform bridge;
        bridge.x = std::min(startEdge, targetEdge) - 4.f;
        bridge.y = bridge.oldY = (start.y + target.y) * 0.5f;
        bridge.w = std::fabs(targetEdge - startEdge) + 8.f;
        bridge.t = P_BRIDGE;
        bridge.timer = 8.f;
        bridge.solid = true;
        plats.push_back(bridge);
        bridgeUsed = true;
        audio.play(SoundEffect::Bridge);
        return true;
    }

    void updatePulledPlatform(float dt) {
        if (!platformPullActive) return;
        if (platformPullTarget < 0 || platformPullTarget >= static_cast<int>(plats.size())) {
            platformPullActive = false; platformPullTarget = -1;
            return;
        }
        Platform& target = plats[platformPullTarget];
        float previousX = target.x;
        platformPullTime = std::min(platformPullTime + dt, platformPullDuration);
        float t = platformPullTime / platformPullDuration;
        float eased = t * t * (3.f - 2.f * t);
        target.x = platformPullStartX + (platformPullEndX - platformPullStartX) * eased;
        target.y = platformPullStartY + (platformPullEndY - platformPullStartY) * eased;
        target.dx = target.x - previousX;
        if (platformPullTime >= platformPullDuration) {
            target.x = target.baseX = platformPullEndX;
            target.y = target.oldY = platformPullEndY;
            target.dx = 0;
            platformPullActive = false; platformPullTarget = -1;
        }
    }

    bool startCatapult() {
        int best = -1;
        float bestCost = 1e9f;
        for (int i = 2; i < static_cast<int>(plats.size()); i++) {
            const Platform& p = plats[i];
            if (!p.solid || p.t != P_NORMAL || i == pl.ground || p.y < 100.f || p.y > WH - 380.f) continue;
            float dx = p.x + p.w * 0.5f - pl.x;
            float dy = p.y - pl.y;
            if (dx * faceDir < 220.f || std::fabs(dx) > 1800.f || dy < -320.f || dy > 800.f) continue;
            float cost = std::fabs(dx) + std::fabs(dy) * 0.4f;
            if (cost < bestCost) { bestCost = cost; best = i; }
        }
        if (best < 0) return false;

        const Platform& target = plats[best];
        catapultTargetPlatform = best;
        catapultStartX = pl.x; catapultStartY = pl.y;
        catapultRideTime = 0;
        float distance = std::hypot(target.x + target.w * 0.5f - pl.x, target.y - pl.y);
        catapultRideDuration = std::clamp(distance / (P_SPEED * 0.85f), 1.f, 7.5f);
        catapultUsed = true; catapultActive = true;
        pl.vx = pl.vy = 0;
        pl.grounded = false; pl.ground = -1;
        audio.play(SoundEffect::Catapult);
        return true;
    }

    void updateCatapult(float dt) {
        if (catapultTargetPlatform < 0 || catapultTargetPlatform >= static_cast<int>(plats.size())) {
            catapultActive = false;
            return;
        }
        const Platform& target = plats[catapultTargetPlatform];
        catapultRideTime = std::min(catapultRideTime + dt, catapultRideDuration);
        float t = catapultRideTime / catapultRideDuration;
        float eased = t;
        float targetX = target.x + target.w * 0.5f;
        float arc = std::min(320.f, std::max(0.f, WH - std::max(catapultStartY, target.y) - pl.h - 100.f));
        pl.x = catapultStartX + (targetX - catapultStartX) * eased;
        pl.y = catapultStartY + (target.y - catapultStartY) * eased + std::sin(t * PI_F) * arc;
        if (catapultRideTime >= catapultRideDuration) {
            pl.x = targetX; pl.y = target.y;
            pl.vx = pl.vy = 0;
            pl.grounded = true; pl.ground = catapultTargetPlatform; pl.drop = 0;
            coyote = 0.10f; airJumps = maxAirJumps; jumping = false;
            catapultActive = false; catapultTargetPlatform = -1;
        }
    }

    void updateFireball(float dt) {
        auto hitJumper = [&](float x, float y) {
            for (Jumper& j : jumpers) {
                if (j.dead) continue;
                if (j.guardian && !prisonGuardAlive) continue;
                if (std::fabs(x - j.a.x) < j.a.w * 0.5f + 14.f &&
                    std::fabs(y - (j.a.y + j.a.h * 0.5f)) < j.a.h * 0.5f + 10.f) {
                    if (j.guardian) {
                        freePrisoner();
                    } else if (j.armor > 0) {
                        j.armor--;
                        j.stun = 0.35f;
                        bonus += 100;
                    } else {
                        j.dead = true;
                        j.playerKilled = true;
                        levelKills++;
                        bonus += 100;
                        if (j.rival) announceRivalDefeat();
                    }
                    return true;
                }
            }
            return false;
        };

        if (fireActive) {
            fireX += fireDir * 900.f * dt;
            fireTimer -= dt;
            if (hitJumper(fireX, fireY) || fireTimer <= 0 || fireX < 0 || fireX > worldW) fireActive = false;
        }

        if (flamethrowerActive) {
            flamethrowerTimer -= dt;
            flameShotCooldown -= dt;
            while (flamethrowerTimer > 0 && flameShotCooldown <= 0) {
                flameShots.push_back({pl.x + flamethrowerDir * (pl.w * 0.5f + 12.f),
                                      pl.y + pl.h * 0.55f, 1.8f, flamethrowerDir});
                flameShotCooldown += 0.06f;
            }
            if (flamethrowerTimer <= 0) flamethrowerActive = false;
        }

        for (size_t i = 0; i < flameShots.size();) {
            Fireball& flame = flameShots[i];
            flame.x += flame.direction * 900.f * dt;
            flame.lifetime -= dt;
            bool remove = flame.lifetime <= 0 || flame.x < 0 || flame.x > worldW;
            if (!remove && hitJumper(flame.x, flame.y)) remove = true;
            if (remove) flameShots.erase(flameShots.begin() + i);
            else i++;
        }
    }

    void updateEnemyProjectiles(float dt, bool canHitPlayer) {
        for (size_t i = 0; i < enemyProjectiles.size();) {
            EnemyProjectile& projectile = enemyProjectiles[i];
            projectile.x += projectile.vx * dt;
            projectile.y += projectile.vy * dt;
            projectile.lifetime -= dt;
            const bool hitPlayer =
                std::fabs(projectile.x - pl.x) < pl.w * 0.5f + 9.f &&
                std::fabs(projectile.y - (pl.y + pl.h * 0.5f)) < pl.h * 0.5f + 9.f;
            const bool expired = projectile.lifetime <= 0.f || projectile.x < 0.f ||
                projectile.x > worldW || projectile.y < 0.f || projectile.y > WH;
            if (hitPlayer || expired) {
                if (hitPlayer && canHitPlayer) applyEnemyProjectileDamage(projectile);
                enemyProjectiles.erase(enemyProjectiles.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                i++;
            }
            if (over) break;
        }
    }

    void freePrisoner() {
        if (!prisonGuardAlive) return;
        prisonGuardAlive = false;
        prisonerFreed = true;
        audio.play(SoundEffect::Rescue);
        if (ghostLifeTimer <= 0) {
            ghostLifeTimer = GHOST_LIFE_DURATION;
            const Platform& prison = plats[prisonPlatformIndex];
            ghostX = prison.x + prison.w * 0.5f;
            ghostY = prison.y;
        }
    }

    void announceRivalDefeat() {
        bonus += 900;
        rivalMessage = "YOU BROKE ITS PATTERN";
        rivalMessageTimer = 2.8f;
    }

    // ------------------------------------------------------------------ jumper AI
    void setJumperSpawnPoint(Jumper& j) {
        j.spawnX = j.a.x;
        j.spawnY = j.a.y;
        j.spawnPlatform = j.a.ground;
        j.spawnArmor = j.armor;
    }

    void updateJumperRespawns(float dt) {
        for (Jumper& j : jumpers) {
            if (!j.dead || j.playerKilled || j.guardian) continue;
            j.respawnTimer -= dt;
            if (j.respawnTimer <= 0.f) respawnJumper(j);
        }
    }

    void respawnJumper(Jumper& j) {
        int platformIndex = -1;
        if (j.spawnPlatform >= 0 && j.spawnPlatform < static_cast<int>(plats.size()) &&
            jumperCanUsePlatform(plats[j.spawnPlatform])) {
            platformIndex = j.spawnPlatform;
        } else {
            float bestScore = std::numeric_limits<float>::max();
            for (int i = 0; i < static_cast<int>(plats.size()); i++) {
                const Platform& p = plats[i];
                if (!jumperCanUsePlatform(p)) continue;
                const float x = p.x + p.w * 0.5f;
                float score = std::fabs(x - j.spawnX) + 0.55f * std::fabs(p.y - j.spawnY);
                if (std::fabs(x - pl.x) < 300.f) score += 650.f;
                if (score < bestScore) {
                    bestScore = score;
                    platformIndex = i;
                }
            }
        }
        if (platformIndex < 0) {
            j.respawnTimer = 2.f;
            return;
        }

        const Platform& p = plats[platformIndex];
        j.a.x = std::clamp(j.spawnX, p.x + j.a.w * 0.5f, p.x + p.w - j.a.w * 0.5f);
        j.a.y = p.y;
        j.a.vx = j.a.vy = 0.f;
        j.a.grounded = true;
        j.a.ground = platformIndex;
        j.a.drop = 0.f;
        j.recoveryPlatform = -1;
        j.recoveryJumpsRemaining = 3;
        j.armor = j.spawnArmor;
        j.delay = rf(1.f, 1.8f);
        j.stun = j.abilityTimer = 0.f;
        j.abilityCooldown = rf(0.7f, 1.4f);
        j.shotCooldown = rf(0.8f, 1.5f);
        j.rivalMode = RivalMode::HUNT;
        j.rivalTimer = 0.f;
        j.rivalCooldown = 1.2f;
        j.rivalIntercept = false;
        j.dead = false;
        j.respawnTimer = 0.f;
    }

    void markJumperForRespawn(Jumper& j) {
        if (j.dead) return;
        j.dead = true;
        j.respawnTimer = j.rival ? 7.f : rf(4.f, 7.f);
    }

    bool jumperCanUsePlatform(const Platform& p) const {
        return p.solid && p.y > 40.f && p.y < WH - 320.f &&
            (p.t == P_NORMAL || p.t == P_SPRING || p.t == P_ICE ||
             p.t == P_CONVEYOR || p.t == P_MOVING || p.t == P_CHECKPOINT);
    }

    bool jumperOnScreen(const Actor& a) const {
        const float sx = a.x - camX - a.w * 0.5f;
        const float sy = SY(a.y + a.h);
        return sx + a.w > 0.f && sx < W && sy + a.h > 0.f && sy < H;
    }

    bool playerNearJumper(const Actor& a) const {
        const float dx = pl.x - a.x;
        const float dy = (pl.y + pl.h * 0.5f) - (a.y + a.h * 0.5f);
        return dx * dx + dy * dy <= JUMPER_FOLLOW_DISTANCE * JUMPER_FOLLOW_DISTANCE;
    }

    bool updateJumperRecovery(Jumper& j, float dt) {
        Actor& a = j.a;
        if (a.grounded) {
            j.recoveryPlatform = -1;
            j.recoveryJumpsRemaining = 3;
            return false;
        }

        const float playerPlatformY = pl.grounded && pl.ground >= 0 &&
                                      pl.ground < static_cast<int>(plats.size())
            ? plats[pl.ground].y : pl.y;
        const bool belowPlayerPlatform = a.y + a.h < playerPlatformY - 12.f;
        if (!belowPlayerPlatform && j.recoveryPlatform < 0) {
            j.recoveryPlatform = -1;
            return false;
        }

        if (j.recoveryPlatform < 0) {
            if (a.vy > -30.f) return false;
            int bestPlatform = -1;
            float bestCost = std::numeric_limits<float>::max();
            for (int i = 0; i < static_cast<int>(plats.size()); i++) {
                const Platform& p = plats[i];
                if (!jumperCanUsePlatform(p)) continue;
                if (std::fabs(p.y - playerPlatformY) > 180.f || p.y <= a.y + 24.f) continue;
                const float targetX = std::clamp(a.x, p.x + a.w * 0.5f, p.x + p.w - a.w * 0.5f);
                const float horizontalGap = std::fabs(targetX - a.x);
                const float verticalGap = p.y - a.y;
                if (horizontalGap > 640.f || verticalGap > 900.f) continue;
                const float cost = horizontalGap + std::fabs(p.y - playerPlatformY) * 0.75f
                                 + verticalGap * 0.2f;
                if (cost < bestCost) {
                    bestCost = cost;
                    bestPlatform = i;
                }
            }
            if (bestPlatform < 0) return false;
            j.recoveryPlatform = bestPlatform;
        }

        if (j.recoveryPlatform >= static_cast<int>(plats.size()) ||
            !jumperCanUsePlatform(plats[j.recoveryPlatform])) {
            j.recoveryPlatform = -1;
            return false;
        }

        const Platform& target = plats[j.recoveryPlatform];
        const float targetX = std::clamp(a.x, target.x + a.w * 0.5f,
                                         target.x + target.w - a.w * 0.5f);
        const float horizontalGap = std::fabs(targetX - a.x);
        const float verticalGap = target.y - a.y;
        if (std::fabs(target.y - playerPlatformY) > 180.f ||
            horizontalGap > 850.f || verticalGap < -320.f || verticalGap > 1050.f) {
            j.recoveryPlatform = -1;
            return false;
        }

        const float desiredSpeed = std::clamp((targetX - a.x) * 1.8f, -440.f, 440.f);
        a.vx = approach(a.vx, desiredSpeed, 1500.f * dt);
        if (verticalGap > 24.f && a.vy <= 0.f && j.recoveryJumpsRemaining > 0) {
            a.vy = JUMP_V * 1.35f;
            j.recoveryJumpsRemaining--;
        }

        bool bounced = false;
        jumperPhysics(j, dt, bounced);
        return true;
    }

    void updateRivalEncounter(float dt) {
        if (!ENABLE_AIS) return;
        rivalSpawnTryTimer = std::max(0.f, rivalSpawnTryTimer - dt);
        if (rivalSpawnedThisLevel || rivalSpawnTryTimer > 0.f) return;
        const float goal = plats[1].x + plats[1].w * 0.5f;
        const float progress = (pl.x - ISLAND_W) / std::max(1.f, goal - ISLAND_W * 2.f);
        if (progress < 0.24f || progress > 0.92f) return;

        int bestPlatform = -1;
        float bestScore = 1e9f;
        const float minX = pl.x + 180.f;
        const float maxX = std::min(worldW - ISLAND_W, pl.x + W * 0.88f);
        const float targetX = std::clamp(pl.x + W * 0.55f, minX, maxX);
        for (int i = 2; i < static_cast<int>(plats.size()); i++) {
            const Platform& p = plats[i];
            const float x = p.x + p.w * 0.5f;
            const float dy = std::fabs(p.y - pl.y);
            if (!jumperCanUsePlatform(p) || x < minX || x > maxX || dy > H * 0.72f) continue;
            const float score = std::fabs(x - targetX) + dy * 0.7f;
            if (score < bestScore) {
                bestScore = score;
                bestPlatform = i;
            }
        }
        if (bestPlatform < 0) {
            rivalSpawnTryTimer = 1.5f;
            return;
        }

        const Platform& platform = plats[bestPlatform];
        Jumper rival;
        rival.rival = true;
        rival.species = JumperSpecies::WRAITH;
        rival.seed = rf(0.f, 2.f * PI_F);
        rival.armor = rivalEncounters >= 3 ? 2 : 1;
        rival.a.w = 40.f;
        rival.a.h = 50.f;
        rival.a.x = platform.x + platform.w * 0.5f;
        rival.a.y = platform.y;
        rival.a.grounded = true;
        rival.a.ground = bestPlatform;
        setJumperSpawnPoint(rival);
        rival.delay = 0.85f;
        rival.rivalCooldown = 1.2f;
        jumpers.push_back(rival);

        rivalSpawnedThisLevel = true;
        rivalEncounters++;
        rivalMessage = rivalEncounters == 1 ? "THE PURSUER HAS FOUND YOU" : "THE PURSUER RETURNS";
        rivalMessageTimer = 3.f;
    }

    void updateRival(Jumper& j, float dt) {
        Actor& a = j.a;
        bool bounced = false;
        if (updateJumperRecovery(j, dt)) {
            if (jumperHasDied(a)) markJumperForRespawn(j);
            return;
        }
        if (j.delay > 0.f) {
            j.delay -= dt;
            a.vx = 0.f;
            jumperPhysics(j, dt, bounced);
            if (jumperHasDied(a)) markJumperForRespawn(j);
            return;
        }

        const float dx = pl.x - a.x;
        const float dy = pl.y - a.y;
        const float distance = std::hypot(dx, dy);
        if (distance < 720.f) {
            const float airborne = (!pl.grounded && pl.vy > -500.f) ? 1.f : 0.f;
            rivalAirHabit += (airborne - rivalAirHabit) * (1.f - std::exp(-0.22f * dt));
        }
        j.rivalCooldown = std::max(0.f, j.rivalCooldown - dt);

        if (j.stun > 0.f) {
            j.stun = std::max(0.f, j.stun - dt);
            a.vx = approach(a.vx, 0.f, 1200.f * dt);
            jumperPhysics(j, dt, bounced);
            if (jumperHasDied(a)) markJumperForRespawn(j);
            return;
        }

        switch (j.rivalMode) {
            case RivalMode::HUNT: {
                if (distance > 720.f) {
                    a.vx = approach(a.vx, 0.f, 700.f * dt);
                    break;
                }
                const float predictedX = pl.x + pl.vx * 0.18f;
                const int dir = predictedX > a.x + 8.f ? 1 : predictedX < a.x - 8.f ? -1 : 0;
                const float speed = std::min(300.f, 235.f + level * 6.f);
                a.vx = approach(a.vx, dir * speed, 1800.f * dt);

                const bool nearCeiling = a.y > WH - 240.f;
                const bool playerBelow = pl.y < a.y - 60.f;
                if (a.grounded) {
                    if (playerBelow && (nearCeiling || std::fabs(dx) < 100.f)) {
                        a.drop = 0.28f;
                        a.grounded = false;
                        a.ground = -1;
                    } else if (!nearCeiling &&
                               ((dir != 0 && !groundAhead(a.x + dir * (a.w * 0.5f + 10.f), a.y)) ||
                                (pl.grounded && pl.y > a.y + 80.f &&
                                 platformReachableUp(a, dir == 0 ? 1 : dir) &&
                                 j.rivalCooldown <= 0.f))) {
                        a.vy = JUMP_V * 1.08f;
                        a.grounded = false;
                        a.ground = -1;
                        j.rivalCooldown = 1.25f;
                    }
                }

                if (j.rivalCooldown <= 0.f && std::fabs(dx) < 390.f && std::fabs(dy) < 190.f) {
                    j.rivalIntercept = rivalAirHabit >= 0.42f && pl.grounded;
                    j.rivalTargetX = std::clamp(pl.x + pl.vx * 0.48f, a.x - 230.f, a.x + 230.f);
                    j.rivalTargetY = pl.y;
                    j.rivalMode = RivalMode::WINDUP;
                    j.rivalTimer = j.rivalIntercept ? 0.62f : 0.52f;
                }
                break;
            }
            case RivalMode::WINDUP:
                a.vx = approach(a.vx, 0.f, 850.f * dt);
                j.rivalTimer -= dt;
                if (j.rivalTimer <= 0.f) {
                    const float attackDx = j.rivalTargetX - a.x;
                    if (j.rivalIntercept) {
                        a.vy = JUMP_V * 1.18f;
                        a.grounded = false;
                        a.ground = -1;
                        a.vx = std::clamp(attackDx * 1.5f, -440.f, 440.f);
                        j.rivalTimer = 0.72f;
                    } else {
                        const int dir = attackDx >= 0.f ? 1 : -1;
                        if (a.grounded && !groundAhead(a.x + dir * (a.w * 0.5f + 10.f), a.y)) {
                            a.vy = JUMP_V * 0.92f;
                            a.grounded = false;
                            a.ground = -1;
                        }
                        a.vx = dir * 520.f;
                        j.rivalTimer = 0.42f;
                    }
                    j.rivalMode = RivalMode::STRIKE;
                }
                break;
            case RivalMode::STRIKE:
                j.rivalTimer -= dt;
                if (j.rivalIntercept) {
                    const float steer = std::clamp((j.rivalTargetX - a.x) * 1.25f, -440.f, 440.f);
                    a.vx = approach(a.vx, steer, 600.f * dt);
                }
                if (j.rivalTimer <= 0.f || (j.rivalIntercept && a.grounded)) {
                    j.rivalMode = RivalMode::RECOVER;
                    j.rivalTimer = 0.82f;
                    j.rivalCooldown = 2.1f;
                    a.vx = approach(a.vx, 0.f, 900.f * dt);
                }
                break;
            case RivalMode::RECOVER:
                j.rivalTimer -= dt;
                a.vx = approach(a.vx, 0.f, 1400.f * dt);
                if (j.rivalTimer <= 0.f) j.rivalMode = RivalMode::HUNT;
                break;
        }
        jumperPhysics(j, dt, bounced);
        if (jumperHasDied(a)) markJumperForRespawn(j);
    }

    bool groundAhead(float x, float y) const {
        for (auto& p : plats)
            if (p.solid && x >= p.x && x <= p.x + p.w && p.y <= y + 6.f && p.y >= y - 80.f) return true;
        return false;
    }
    bool platformReachableUp(const Actor& a, int dir) const {
        float x0 = a.x, x1 = a.x + dir * 210.f;
        float lo = std::min(x0, x1) - 20.f, hi = std::max(x0, x1) + 20.f;
        for (auto& p : plats)
            if (p.solid && p.y > a.y + 18.f && p.y < a.y + 135.f && p.x < hi && p.x + p.w > lo) return true;
        return false;
    }

    void jumperPhysics(Jumper& j, float dt, bool& bounced) {
        if ((j.species == JumperSpecies::GLIDER || j.species == JumperSpecies::WRAITH) &&
            !j.a.grounded && j.a.vy < 0.f)
            j.a.vy += G * 0.65f * dt;
        physics(j.a, dt, bounced);
    }

    bool jumperHasDied(const Actor& a) const {
        if (a.y + a.h > CEIL_Y || a.y < LAVA_Y) return true;
        return a.grounded && a.ground >= 0 && a.ground < static_cast<int>(plats.size()) &&
            plats[a.ground].t == P_SPIKE;
    }

    bool blinkJumper(Jumper& j, float dx, float blinkDistance, float cooldown) {
        Actor& a = j.a;
        if (!a.grounded || std::fabs(dx) < 100.f || std::fabs(dx) > JUMPER_FOLLOW_DISTANCE) return false;
        const float targetX = a.x + std::copysign(std::min(blinkDistance, std::fabs(dx) * 0.55f), dx);
        for (int i = 0; i < static_cast<int>(plats.size()); i++) {
            const Platform& p = plats[i];
            if (!jumperCanUsePlatform(p) || std::fabs(p.y - a.y) > 70.f) continue;
            if (targetX < p.x + a.w * 0.5f || targetX > p.x + p.w - a.w * 0.5f) continue;
            a.x = targetX; a.y = p.y; a.grounded = true; a.ground = i;
            j.abilityTimer = 0.3f;
            j.abilityCooldown = cooldown;
            return true;
        }
        return false;
    }

    void shootJumperProjectile(Jumper& j, float dx, EnemyProjectileType type) {
        Actor& a = j.a;
        const int direction = dx > 0.f ? 1 : -1;
        const float x = a.x + direction * (a.w * 0.5f + 8.f);
        const float y = a.y + a.h * 0.58f;
        const float targetY = pl.y + pl.h * 0.5f;
        const float speed = type == EnemyProjectileType::GUST ? 520.f :
                            type == EnemyProjectileType::FROST ? 360.f :
                            type == EnemyProjectileType::TOXIC ? 380.f : 420.f;
        const float flightTime = std::max(0.16f, std::fabs(dx) / speed);
        const float vy = std::clamp((targetY - y) / flightTime, -300.f, 300.f);
        enemyProjectiles.push_back({x, y, direction * speed, vy, 1.8f, type});
        j.shotCooldown = type == EnemyProjectileType::FROST ? 2.5f :
                         type == EnemyProjectileType::TOXIC ? 2.4f :
                         type == EnemyProjectileType::GUST ? 2.2f : 2.1f;
    }

    void updateJumper(Jumper& j, float dt) {
        if (j.dead || !jumperOnScreen(j.a)) return;
        if (j.guardian) {
            updatePrisonGuard(j, dt);
            return;
        }
        if (j.rival) {
            updateRival(j, dt);
            return;
        }
        Actor& a = j.a;
        bool b = false;
        if (updateJumperRecovery(j, dt)) {
            if (jumperHasDied(a)) markJumperForRespawn(j);
            return;
        }
        if (j.delay > 0) {
            j.delay -= dt; a.vx = 0;
            jumperPhysics(j, dt, b);
            if (jumperHasDied(a)) markJumperForRespawn(j);
            return;
        }
        j.abilityCooldown = std::max(0.f, j.abilityCooldown - dt);
        j.abilityTimer = std::max(0.f, j.abilityTimer - dt);
        j.shotCooldown = std::max(0.f, j.shotCooldown - dt);
        const bool playerNearby = playerNearJumper(a);
        if (j.stun > 0) {
            j.stun -= dt; a.vx = 0;
            jumperPhysics(j, dt, b);
        } else if (!playerNearby) {
            a.vx = 0;
            j.abilityTimer = 0;
            jumperPhysics(j, dt, b);
        } else {
            float dx = pl.x - a.x;
            int dir = std::fabs(dx) < 10.f ? 0 : (dx > 0 ? 1 : -1);
            float speed = std::min(320.f, 205.f + level * 13.f);
            if (j.species == JumperSpecies::SKITTER) speed *= 1.45f;
            else if (j.species == JumperSpecies::BULWARK) speed *= 0.72f;
            else if (j.species == JumperSpecies::ALPHA) speed *= 1.15f;
            else if (j.species == JumperSpecies::TITAN) speed *= 0.62f;
            if ((j.species == JumperSpecies::DASHER || j.species == JumperSpecies::ALPHA) &&
                j.abilityCooldown <= 0.f &&
                std::fabs(dx) > 100.f && std::fabs(dx) < 560.f) {
                j.abilityTimer = 0.42f;
                j.abilityCooldown = 2.4f;
            }
            if (j.species == JumperSpecies::BLINKER && j.abilityCooldown <= 0.f)
                blinkJumper(j, dx, 120.f, 3.f);
            else if (j.species == JumperSpecies::WRAITH && j.abilityCooldown <= 0.f)
                blinkJumper(j, dx, 190.f, 4.f);
            if (j.shotCooldown <= 0.f && std::fabs(dx) > 70.f) {
                if (j.species == JumperSpecies::SPITTER || j.species == JumperSpecies::ALPHA)
                    shootJumperProjectile(j, dx, EnemyProjectileType::FIRE);
                else if (j.species == JumperSpecies::FROSTLING)
                    shootJumperProjectile(j, dx, EnemyProjectileType::FROST);
                else if (j.species == JumperSpecies::TOXIC)
                    shootJumperProjectile(j, dx, EnemyProjectileType::TOXIC);
                else if (j.species == JumperSpecies::GALE)
                    shootJumperProjectile(j, dx, EnemyProjectileType::GUST);
            }
            bool ice = a.grounded && a.ground >= 0 && plats[a.ground].t == P_ICE;
            const float dashMultiplier =
                (j.species == JumperSpecies::DASHER || j.species == JumperSpecies::ALPHA) &&
                j.abilityTimer > 0.f ? 1.8f : 1.f;
            float target = dir * speed * dashMultiplier * (0.92f + 0.08f * std::sin(worldTime + j.seed));
            a.vx = approach(a.vx, target, (ice ? 300.f : 3000.f) * dt);

            if (a.grounded) {
                bool nearCeil = a.y > WH - 240.f;
                bool wantDown = nearCeil || pl.y < a.y - 50.f;
                bool doJump = false;
                if (wantDown && (nearCeil || std::fabs(dx) < 60.f)) {
                    a.drop = 0.28f; a.grounded = false; a.ground = -1;
                } else {
                    if (dir != 0 && !wantDown && !groundAhead(a.x + dir * (a.w * 0.5f + 8.f), a.y)) doJump = true;
                    if (!doJump && pl.grounded && pl.y > a.y + 80.f &&
                        platformReachableUp(a, dir == 0 ? 1 : dir) &&
                        j.abilityCooldown <= 0.f) {
                        doJump = true;
                        j.abilityCooldown = 1.2f;
                    }
                    const bool hopperJump =
                        (j.species == JumperSpecies::HOPPER || j.species == JumperSpecies::ALPHA) &&
                        pl.grounded && pl.y > a.y + 55.f &&
                        platformReachableUp(a, dir == 0 ? 1 : dir) &&
                        std::fabs(dx) < 700.f;
                    const bool titanJump = j.species == JumperSpecies::TITAN &&
                        pl.grounded && pl.y > a.y + 75.f &&
                        platformReachableUp(a, dir == 0 ? 1 : dir) &&
                        std::fabs(dx) < 220.f;
                    if ((hopperJump || titanJump) && !wantDown && j.abilityCooldown <= 0.f) {
                        doJump = true;
                        j.abilityCooldown = titanJump ? 2.4f : 1.55f;
                    }
                    if (doJump) {
                        const float jumpMultiplier = titanJump ? 1.15f :
                            (hopperJump ? 1.3f : 0.97f);
                        a.vy = JUMP_V * jumpMultiplier; a.grounded = false; a.ground = -1;
                    }
                }
            }
            jumperPhysics(j, dt, b);
        }
        if (jumperHasDied(a)) markJumperForRespawn(j);
    }

    void updatePrisonGuard(Jumper& j, float dt) {
        if (!prisonGuardAlive || prisonPlatformIndex < 0) return;
        const Platform& prison = plats[prisonPlatformIndex];
        Actor& guard = j.a;
        float minX = prison.x + guard.w * 0.5f;
        float maxX = prison.x + prison.w - guard.w * 0.5f;
        float targetX = playerNearJumper(guard)
            ? std::clamp(pl.x, minX, maxX)
            : guard.x;
        float maxSpeed = 85.f;
        float targetSpeed = std::clamp(targetX - guard.x, -maxSpeed, maxSpeed);
        guard.vx = approach(guard.vx, targetSpeed, 700.f * dt);
        guard.x = std::clamp(guard.x + guard.vx * dt, minX, maxX);
        if ((guard.x <= minX && guard.vx < 0) || (guard.x >= maxX && guard.vx > 0))
            guard.vx = 0;
        guard.y = prison.y;
        guard.vy = 0;
        guard.grounded = true;
        guard.ground = prisonPlatformIndex;
        guard.drop = 0;
    }

    // ------------------------------------------------------------------ interactions
    void performSaberSlash() {
        constexpr float slashDuration = 0.24f;
        saberSlashTimer = slashDuration;
        saberSlashCooldown = 0.52f;
        audio.play(SoundEffect::SaberSlash);

        int targetIndex = -1;
        float targetCost = std::numeric_limits<float>::max();
        for (int i = 0; i < static_cast<int>(jumpers.size()); i++) {
            const Jumper& j = jumpers[i];
            if (j.dead || j.delay > 0.f || (j.guardian && !prisonGuardAlive)) continue;
            const float forwardDistance = (j.a.x - pl.x) * faceDir;
            const float verticalDistance =
                std::fabs((j.a.y + j.a.h * 0.5f) - (pl.y + pl.h * 0.5f));
            if (forwardDistance < -10.f || forwardDistance > 112.f || verticalDistance > 58.f)
                continue;
            const float cost = forwardDistance + verticalDistance * 0.7f;
            if (cost < targetCost) {
                targetCost = cost;
                targetIndex = i;
            }
        }
        if (targetIndex < 0) return;

        Jumper& target = jumpers[targetIndex];
        if (target.guardian) {
            freePrisoner();
            return;
        }
        if (target.armor > 0) {
            target.armor--;
            target.stun = 0.55f;
            if (target.rival && target.armor == 0) {
                rivalMessage = "ITS ARMOR IS CRACKED";
                rivalMessageTimer = 1.8f;
            }
        } else {
            target.dead = true;
            target.playerKilled = true;
            levelKills++;
            if (target.rival) announceRivalDefeat();
        }
        bonus += 100;
    }

    void collidePlayerJumpers(float dt) {
        for (auto& j : jumpers) {
            if (j.dead) continue;
            if (j.guardian && !prisonGuardAlive) continue;
            if (j.delay > 0 || j.stun > 0) continue;
            if (std::fabs(pl.x - j.a.x) > (pl.w + j.a.w) * 0.42f) continue;
            if (pl.y > j.a.y + j.a.h + 4.f || pl.y + pl.h < j.a.y) continue;
            if (pl.vy < 0 && pl.y > j.a.y + j.a.h * 0.45f) {  // stomp!
                if (j.guardian) {
                    freePrisoner();
                } else if (j.armor > 0) {
                    j.armor--;
                    j.stun = 0.35f;
                    if (j.rival && j.armor == 0) {
                        rivalMessage = "ITS ARMOR IS CRACKED";
                        rivalMessageTimer = 1.8f;
                    }
                } else {
                    j.dead = true;
                    j.playerKilled = true;
                    levelKills++;
                    if (j.rival) announceRivalDefeat();
                }
                audio.play(SoundEffect::Stomp);
                pl.vy = 640.f; pl.grounded = false; pl.ground = -1; jumping = false;
                airJumps = maxAirJumps;
                bonus += 100;
            } else if (applyContactDamage(JUMPER_DAMAGE_RATE, dt)) {
                return;
            }
        }
    }

    void collideHazards(float dt) {
        for (const Hazard& h : hazards) {
            if (std::fabs(pl.x - h.x) < pl.w * 0.5f + 18.f &&
                std::fabs(pl.y + pl.h * 0.5f - h.y) < pl.h * 0.5f + 12.f) {
                if (applyContactDamage(HAZARD_DAMAGE_RATE, dt)) return;
            }
        }
    }

    bool applyContactDamage(float damagePerSecond, float dt) {
        if (dt <= 0.f || over || arrived || invuln > 0) return false;
        if (shieldTimer > 0) {
            hitPlayer();
            return true;
        }
        health = std::max(0.f, health - damagePerSecond * incomingDamageScale() * dt);
        if (damageSoundTimer <= 0.f) {
            audio.play(SoundEffect::Damage);
            damageSoundTimer = 0.55f;
            spawnBloodBurst(health <= 0.f ? 14 : 8);
        } else if (health <= 0.f) {
            spawnBloodBurst(14);
        }
        if (health > 0.f) return false;
        loseLife();
        return true;
    }

    void applyPoisonDamage() {
        if (over || arrived || invuln > 0.f || shieldTimer > 0.f) return;
        health = std::max(0.f, health - 3.f * incomingDamageScale());
        if (damageSoundTimer <= 0.f) {
            audio.play(SoundEffect::Damage);
            damageSoundTimer = 0.55f;
        }
        spawnBloodBurst(health <= 0.f ? 12 : 4);
        if (health <= 0.f) loseLife();
    }

    void applyEnemyProjectileDamage(const EnemyProjectile& projectile) {
        if (over || arrived || invuln > 0) return;
        if (shieldTimer > 0) {
            hitPlayer();
            return;
        }
        const float damage = projectile.type == EnemyProjectileType::FROST ? 13.f :
                             projectile.type == EnemyProjectileType::TOXIC ? 10.f :
                             projectile.type == EnemyProjectileType::GUST ? 12.f : 16.f;
        health = std::max(0.f, health - damage * incomingDamageScale());
        if (projectile.type == EnemyProjectileType::FROST) {
            freezeTimer = std::max(freezeTimer, 0.72f);
            slowTimer = std::max(slowTimer, 1.6f);
            jbuf = 0.f;
        } else if (projectile.type == EnemyProjectileType::TOXIC) {
            poisonTimer = std::max(poisonTimer, 4.f);
            poisonTickTimer = std::max(poisonTickTimer, 0.72f);
        } else if (projectile.type == EnemyProjectileType::GUST) {
            const float direction = projectile.vx >= 0.f ? 1.f : -1.f;
            pl.vx = direction * 640.f;
            pl.vy = std::max(pl.vy, 270.f);
            pl.grounded = false;
            pl.ground = -1;
            jbuf = 0.f;
        }
        if (damageSoundTimer <= 0.f) {
            audio.play(SoundEffect::Damage);
            damageSoundTimer = 0.55f;
        }
        spawnBloodBurst(health <= 0.f ? 14 : 7);
        if (health <= 0.f) loseLife();
    }

    void respawnPlayer() {
        int best = -1;
        if (checkpointPlatform >= 0 && checkpointPlatform < (int)plats.size() &&
            plats[checkpointPlatform].solid && plats[checkpointPlatform].t == P_CHECKPOINT) {
            best = checkpointPlatform;
        }
        // respawn on the closest safe, flat platform (keeps your progress in the world)
        if (best < 0) {
            float bc = 1e9f;
            for (int i = 0; i < (int)plats.size(); i++) {
                const Platform& p = plats[i];
                if (!p.solid || p.t != P_NORMAL || !(p.fixed || (p.y > 180.f && p.y < 560.f))) continue;
                float cost = std::fabs(p.x + p.w * 0.5f - pl.x) + 0.4f * std::fabs(p.y - 330.f) - 0.2f * p.w;
                if (cost < bc) { bc = cost; best = i; }
            }
        }
        if (best < 0) best = 0;
        const Platform& p = plats[best];
        pl.x = p.x + p.w * 0.5f; pl.y = p.y; pl.vx = pl.vy = 0;
        pl.grounded = true; pl.ground = best; pl.drop = 0;
        health = MAX_PLAYER_HEALTH;
        slowTimer = freezeTimer = poisonTimer = poisonTickTimer = 0;
    }

    void hitPlayer(bool ignoreInvulnerability = false) {
        if (!ignoreInvulnerability && invuln > 0) return;
        audio.play(SoundEffect::Damage);
        if (shieldTimer > 0) {
            shieldTimer = 0;
            respawnPlayer();
            invuln = 1.5f;
            audio.play(SoundEffect::Respawn);
            return;
        }
        spawnBloodBurst(14);
        loseLife();
    }

    void spawnBloodBurst(int count) {
        const float originX = pl.x + rf(-pl.w * 0.25f, pl.w * 0.25f);
        const float originY = pl.y + pl.h * 0.55f;
        constexpr Color shades[] = {
            {0.72f, 0.035f, 0.09f, 1.f},
            {0.92f, 0.10f, 0.16f, 1.f},
            {0.48f, 0.015f, 0.055f, 1.f}
        };
        for (int i = 0; i < count && bloodParticles.size() < 180; i++) {
            const float maxLife = rf(0.28f, 0.58f);
            bloodParticles.push_back({
                originX, originY, rf(-230.f, 230.f), rf(70.f, 300.f),
                maxLife, maxLife, rf(2.f, 4.5f),
                shades[rng() % 3]
            });
        }
    }

    void updateBloodParticles(float dt) {
        for (std::size_t i = 0; i < bloodParticles.size();) {
            BloodParticle& particle = bloodParticles[i];
            particle.life -= dt;
            if (particle.life <= 0.f) {
                bloodParticles.erase(bloodParticles.begin() + i);
                continue;
            }
            particle.x += particle.vx * dt;
            particle.y += particle.vy * dt;
            particle.vx *= std::exp(-2.4f * dt);
            particle.vy -= 620.f * dt;
            i++;
        }
    }

    void drawBloodParticles(Renderer& R) const {
        for (const BloodParticle& particle : bloodParticles) {
            const float x = particle.x - camX;
            const float y = SY(particle.y);
            if (x < -8.f || x > W + 8.f || y < -8.f || y > H + 8.f) continue;
            const float alpha = std::clamp(particle.life / particle.maxLife, 0.f, 1.f);
            R.rect(x - particle.size * 0.5f, y - particle.size,
                   particle.size, particle.size * 1.6f,
                   {particle.color.r, particle.color.g, particle.color.b, alpha});
        }
    }

    void loseLife() {
        if (ghostLifeTimer > 0) {
            ghostLifeTimer = 0;
            audio.play(SoundEffect::LifeLost);
            respawnPlayer();
            invuln = 2.5f;
            audio.play(SoundEffect::Respawn);
            return;
        }
        lives--;
        audio.play(SoundEffect::LifeLost);
        if (lives <= 0) {
            over = true;
            audio.play(SoundEffect::GameOver);
            return;
        }
        respawnPlayer();
        invuln = 2.5f;
        audio.play(SoundEffect::Respawn);
    }

    void updateCoins() {
        for (auto& p : plats) {
            if (!p.solid) continue;
            float cx = p.x + p.w * 0.5f, cy = p.y + 55.f;
            bool collected = std::fabs(pl.x - cx) < 26.f && std::fabs(pl.y + pl.h * 0.5f - cy) < 34.f;
            if (p.coin && collected) {
                p.coin = false; bonus += 20; totalCoins++;
                audio.play(SoundEffect::Coin);
                if (totalCoins % 20 == 0 && lives < 6) lives++;
            }
            if (p.power != POWER_NONE && collected) {
                collectPowerup(p.power);
                p.power = POWER_NONE;
            }
        }
    }

    // ------------------------------------------------------------------ drawing bits
    void drawCelestialBackdrop(Renderer& R, const BackgroundTheme& theme) const {
        for (const BackgroundStar& star : backgroundStars) {
            float x = star.x - camX * BACKGROUND_PARALLAX_X;
            float y = H - (star.y - camY * BACKGROUND_PARALLAX_Y);
            if (x < -3.f || x > W + 3.f || y < -3.f || y > H + 3.f) continue;
            R.rect(x, y, star.size, star.size, theme.star);
            if (star.size > 2.f)
                R.rect(x - 1.f, y + star.size * 0.5f, star.size + 2.f, 1.f,
                       {theme.star.r, theme.star.g, theme.star.b, theme.star.a * 0.45f});
        }

        for (std::size_t i = 0; i < celestialBodies.size(); i++) {
            const CelestialBody& body = celestialBodies[i];
            float x = body.x - camX * BACKGROUND_PARALLAX_X;
            float y = H - (body.y - camY * BACKGROUND_PARALLAX_Y);
            if (x < -body.radius * 3.f || x > W + body.radius * 3.f ||
                y < -body.radius * 3.f || y > H + body.radius * 3.f) continue;
            const Color surface = body.palette == 0 ? theme.moon
                                  : body.palette == 1 ? theme.planet
                                  : theme.accent;
            drawCelestialBody(R, x, y, body, surface, theme.accent);
        }
    }

    void drawCelestialBody(Renderer& R, float cx, float cy, const CelestialBody& body,
                           Color surface, Color ringColor) const {
        const float radius = body.radius;
        auto glow = [&](float rx, float ry, float strength) {
            for (int dy = -static_cast<int>(ry); dy <= static_cast<int>(ry); dy += 4) {
                float t = static_cast<float>(dy) / ry;
                float halfWidth = rx * std::sqrt(std::max(0.f, 1.f - t * t));
                R.rect(cx - halfWidth, cy + dy, halfWidth * 2.f, 4.f,
                       {ringColor.r, ringColor.g, ringColor.b, strength * (1.f - t * t)});
            }
        };
        glow(radius * 2.8f, radius * 1.8f, 0.025f);
        glow(radius * 2.1f, radius * 1.4f, 0.025f);

        if (body.ringed) {
            const int outerY = static_cast<int>(radius * 0.78f);
            const float outerX = radius * 2.4f;
            const float innerX = radius * 1.38f;
            const float innerY = radius * 0.38f;
            for (int dy = -outerY; dy <= outerY; dy += 2) {
                float t = static_cast<float>(dy) / outerY;
                float outer = outerX * std::sqrt(std::max(0.f, 1.f - t * t));
                float inner = std::fabs(dy) < innerY
                    ? innerX * std::sqrt(std::max(0.f, 1.f - (dy * dy) / (innerY * innerY)))
                    : 0.f;
                Color ring = ringColor;
                ring.a *= 1.f - std::fabs(t);
                R.rect(cx - outer, cy + dy, outer - inner, 2.f, ring);
                R.rect(cx + inner, cy + dy, outer - inner, 2.f, ring);
            }
        }

        for (int dy = -static_cast<int>(radius); dy <= static_cast<int>(radius); dy += 2) {
            float t = static_cast<float>(dy) / radius;
            float halfWidth = radius * std::sqrt(std::max(0.f, 1.f - t * t));
            float shade = 0.84f + 0.12f * (1.f - std::fabs(t));
            R.rect(cx - halfWidth, cy + dy, halfWidth * 2.f, 2.f,
                   {surface.r * shade, surface.g * shade, surface.b * shade, surface.a});
        }

        auto crater = [&](float x, float y, float r) {
            for (int dy = -static_cast<int>(r); dy <= static_cast<int>(r); dy += 2) {
                float t = static_cast<float>(dy) / r;
                float halfWidth = r * std::sqrt(std::max(0.f, 1.f - t * t));
                R.rect(x - halfWidth, y + dy, halfWidth * 2.f, 2.f,
                       {0.2f, 0.25f, 0.4f, 0.2f});
            }
        };
        crater(cx - radius * 0.36f, cy - radius * 0.26f, radius * 0.16f);
        crater(cx + radius * 0.39f, cy + radius * 0.2f, radius * 0.1f);
    }

    void drawBackgroundClouds(Renderer& R, const BackgroundTheme& theme) const {
        const Color cloudColor = theme.cloud;
        const Color glow{theme.accent.r, theme.accent.g, theme.accent.b, 0.06f};
        const Color highlight{theme.star.r, theme.star.g, theme.star.b, 0.24f};
        for (const Cloud& cloud : clouds) {
            float x = cloud.x - camX * BACKGROUND_PARALLAX_X;
            float y = H - (cloud.y - camY * BACKGROUND_PARALLAX_Y) - cloud.h * 0.5f;
            if (x > W + cloud.w || x + cloud.w < 0 || y > H + cloud.h || y + cloud.h < 0) continue;

            float crownX = 0.30f + cloud.shape * 0.10f;
            float crownW = 0.30f + cloud.shape * 0.08f;
            R.rect(x + cloud.w * 0.10f, y + cloud.h * 0.24f, cloud.w * 0.80f, cloud.h * 0.62f, glow);
            R.rect(x + cloud.w * 0.08f, y + cloud.h * 0.48f, cloud.w * 0.84f, cloud.h * 0.42f, cloudColor);
            R.rect(x + cloud.w * 0.12f, y + cloud.h * 0.30f, cloud.w * 0.25f, cloud.h * 0.48f, cloudColor);
            R.rect(x + cloud.w * crownX, y + cloud.h * 0.10f, cloud.w * crownW, cloud.h * 0.72f, cloudColor);
            R.rect(x + cloud.w * 0.66f, y + cloud.h * 0.34f, cloud.w * 0.23f, cloud.h * 0.42f, cloudColor);
            R.rect(x + cloud.w * 0.16f, y + cloud.h * 0.31f, cloud.w * 0.16f, cloud.h * 0.08f, highlight);
            R.rect(x + cloud.w * (crownX + 0.06f), y + cloud.h * 0.13f, cloud.w * crownW * 0.62f, cloud.h * 0.08f, highlight);
            R.rect(x + cloud.w * 0.70f, y + cloud.h * 0.35f, cloud.w * 0.12f, cloud.h * 0.07f, highlight);
        }
    }

    void drawDistantMountains(Renderer& R, const BackgroundTheme& theme) const {
        constexpr float stripWidth = 4.f;
        for (int layer = 0; layer < 2; layer++) {
            const float baseY = (layer == 0 ? H * 0.88f : H * 0.94f) +
                                camY * BACKGROUND_PARALLAX_Y;
            const float height = layer == 0 ? 115.f : 72.f;
            const Color color = layer == 0 ? theme.farMountain : theme.nearMountain;
            for (float x = 0; x < W; x += stripWidth) {
                float worldX = x + camX * BACKGROUND_PARALLAX_X;
                float t = worldX / backdropWidth;
                float ridge = 0.5f
                    + 0.25f * std::sin(t * 2.f * PI_F * 2.f + layer * 1.3f)
                    + 0.16f * std::sin(t * 2.f * PI_F * 5.f + layer * 2.1f)
                    + 0.09f * std::sin(t * 2.f * PI_F * 11.f);
                float top = baseY - height * ridge;
                R.rect(x, top, stripWidth + 1.f, H - top, color);
            }
        }
    }

    void drawPowerup(Renderer& R, const Platform& p) const {
        if (p.power == POWER_NONE || !p.solid) return;
        float cx = p.x + p.w * 0.5f - camX;
        float cy = SY(p.y + 55.f);
        if (cx < -24 || cx > W + 24 || cy < -24 || cy > H + 24) return;
        float s = 8.f + 1.5f * std::sin(time * 5.f + p.x);
        Color color, shine{1.f, 1.f, 1.f, 0.9f};
        switch (p.power) {
            case POWER_SHIELD: color = {0.25f, 0.85f, 1.f, 1}; break;
            case POWER_SPEED: color = {1.f, 0.52f, 0.12f, 1}; break;
            case POWER_PARACHUTE: color = {0.25f, 1.f, 0.55f, 1}; break;
            case POWER_HEALTH: color = {1.f, 0.2f, 0.32f, 1.f}; break;
            default: color = {0.78f, 0.38f, 1.f, 1}; break;
        }
        if (p.power == POWER_HEALTH) {
            R.rect(cx - s, cy - s * 0.48f, s * 0.9f, s * 0.62f, color);
            R.rect(cx + s * 0.1f, cy - s * 0.48f, s * 0.9f, s * 0.62f, color);
            R.rect(cx - s, cy - s * 0.05f, s * 2.f, s * 0.7f, color);
            R.rect(cx - s * 0.72f, cy + s * 0.48f, s * 1.44f, s * 0.38f, color);
            R.rect(cx - s * 0.38f, cy + s * 0.82f, s * 0.76f, s * 0.3f, color);
            R.rect(cx - s * 0.62f, cy - s * 0.42f, s * 0.32f, s * 0.22f, shine);
            return;
        } else {
            R.rect(cx - s, cy - s, s * 2, s * 2, color);
        }
        if (p.power == POWER_SPEED) {
            R.rect(cx - s * 0.55f, cy - 3, s * 1.1f, 2, shine);
            R.rect(cx - s * 0.35f, cy + 2, s * 0.9f, 2, shine);
        } else if (p.power == POWER_JUMP) {
            R.rect(cx - 2, cy - s * 0.55f, 4, s * 1.1f, shine);
            R.rect(cx - s * 0.45f, cy - s * 0.5f, 3, 3, shine);
            R.rect(cx + s * 0.2f, cy - s * 0.5f, 3, 3, shine);
        } else if (p.power == POWER_PARACHUTE) {
            R.rect(cx - s * 0.55f, cy - s * 0.55f, s * 1.1f, 3, shine);
            R.rect(cx - s * 0.85f, cy - s * 0.2f, s * 1.7f, 3, shine);
            R.rect(cx - 1.5f, cy - s * 0.2f, 3, s * 0.9f, shine);
        } else {
            R.rect(cx - 1.5f, cy - s * 0.55f, 3, s * 1.1f, shine);
            R.rect(cx - s * 0.55f, cy - 1.5f, s * 1.1f, 3, shine);
        }
    }

    void drawFallingObjects(Renderer& R) const {
        for (const FallingObject& object : fallingObjects) {
            const float cx = object.x - camX;
            const float cy = SY(object.y);
            if (cx < -40.f || cx > W + 40.f || cy < -50.f || cy > H + 50.f) continue;

            if (object.type == FallingObjectType::POWERUP) {
                for (int trail = 2; trail >= 0; trail--) {
                    const float alpha = 0.12f + (2 - trail) * 0.08f;
                    const float offset = object.size * (0.55f + trail * 0.45f);
                    R.rect(cx - 2.f, cy + offset, 4.f, 7.f,
                           {0.6f, 0.8f, 1.f, alpha});
                }
                Platform icon;
                icon.x = object.x - 60.f;
                icon.w = 120.f;
                icon.y = object.y - 55.f;
                icon.power = object.power;
                drawPowerup(R, icon);
                continue;
            }

            const float blink = 0.55f + 0.45f * std::sin(worldTime * 18.f + object.spin);
            R.rect(cx - 13.f, cy - 12.f, 26.f, 26.f, {1.f, 0.18f, 0.025f, 0.16f * blink});
            R.quad(cx - 9.f, cy - 9.f, 18.f, 18.f,
                   {0.22f, 0.025f, 0.035f, 1.f}, {0.78f, 0.055f, 0.035f, 1.f});
            R.rect(cx - 5.f, cy - 6.f, 4.f, 3.f, {1.f, 0.45f, 0.25f, 0.9f});
            R.rect(cx + 2.f, cy + 6.f, 7.f, 3.f, {0.3f, 0.3f, 0.34f, 1.f});
            R.rect(cx + 6.f, cy + 8.f, 3.f, 6.f, {1.f, 0.75f, 0.18f, blink});
            if (object.landed && object.fuse < 0.45f && blink > 0.65f)
                R.rect(cx - 16.f, cy - 16.f, 32.f, 2.f, {1.f, 0.75f, 0.15f, blink});
        }

        for (const BlastEffect& blast : blastEffects) {
            const float progress = 1.f - std::clamp(blast.lifetime / 0.38f, 0.f, 1.f);
            const float radius = blast.radius * progress;
            const float cx = blast.x - camX;
            const float cy = SY(blast.y);
            const float alpha = 1.f - progress;
            if (cx < -radius - 20.f || cx > W + radius + 20.f ||
                cy < -radius - 20.f || cy > H + radius + 20.f) continue;
            R.rect(cx - radius, cy - 3.f, radius * 2.f, 6.f,
                   {1.f, 0.32f, 0.035f, 0.42f * alpha});
            R.rect(cx - 3.f, cy - radius, 6.f, radius * 2.f,
                   {1.f, 0.72f, 0.12f, 0.42f * alpha});
            for (int ray = 0; ray < 12; ray++) {
                const float angle = ray * (2.f * PI_F / 12.f);
                const float x = cx + std::cos(angle) * radius * 0.78f;
                const float y = cy - std::sin(angle) * radius * 0.78f;
                R.rect(x - 3.f, y - 3.f, 6.f, 6.f,
                       {1.f, ray % 2 ? 0.3f : 0.72f, 0.06f, alpha});
            }
        }
    }

    void drawPlatform(Renderer& R, const Platform& p) {
        float sx = p.x - camX;
        if (sx > W + 10 || sx + p.w < -10) return;
        float sy = SY(p.y);
        if (sy < -20 || sy > H + 20) return;
        Color top, body;
        switch (p.t) {
            case P_NORMAL: top = {0.35f, 0.80f, 0.40f, 1}; body = {0.36f, 0.26f, 0.18f, 1}; break;
            case P_CAR_PLATFORM: top = {0.45f, 0.88f, 0.60f, 1}; body = {0.18f, 0.48f, 0.34f, 1}; break;
            case P_PRISON: top = {0.62f, 0.68f, 0.76f, 1}; body = {0.22f, 0.26f, 0.34f, 1}; break;
            case P_BROKEN: top = {0.90f, 0.72f, 0.40f, 1}; body = {0.58f, 0.42f, 0.26f, 1}; break;
            case P_SPRING: top = {1.00f, 0.42f, 0.82f, 1}; body = {0.62f, 0.15f, 0.52f, 1}; break;
            case P_TELEPORT: top = {0.30f, 1.00f, 0.95f, 1}; body = {0.10f, 0.45f, 0.55f, 1}; break;
            case P_ICE: top = {0.88f, 0.98f, 1.00f, 1}; body = {0.50f, 0.76f, 0.92f, 1}; break;
            case P_CONVEYOR: top = {1.00f, 0.65f, 0.20f, 1}; body = {0.45f, 0.30f, 0.15f, 1}; break;
            case P_BLINK: top = {0.82f, 0.52f, 1.00f, 1}; body = {0.42f, 0.26f, 0.64f, 1}; break;
            case P_SPIKE: top = {0.90f, 0.20f, 0.20f, 1}; body = {0.35f, 0.10f, 0.12f, 1}; break;
            case P_CHECKPOINT: top = {1.00f, 0.88f, 0.28f, 1}; body = {0.46f, 0.34f, 0.12f, 1}; break;
            case P_BRIDGE: top = {0.35f, 0.92f, 1.f, 1}; body = {0.08f, 0.38f, 0.58f, 1}; break;
            case P_TILTING: top = {1.00f, 0.72f, 0.24f, 1}; body = {0.55f, 0.25f, 0.10f, 1}; break;
            default: top = {0.40f, 0.72f, 1.00f, 1}; body = {0.20f, 0.30f, 0.62f, 1}; break;
        }
        if (p.fixed && p.t != P_CHECKPOINT && p.t != P_CAR_PLATFORM && p.t != P_PRISON) { top = {1.f, 0.85f, 0.25f, 1}; body = {0.45f, 0.35f, 0.15f, 1}; }
        float a = 1.f, jx = 0.f, jy = 0.f;
        if (p.t == P_BLINK) a = p.alpha;
        if (p.t == P_BRIDGE) a = p.alpha;
        if (p.t == P_BROKEN) {
            if (p.state == 1) jx = std::sin(time * 90.f) * 2.5f;
            if (p.state == 2) { a = std::max(0.f, 1.f - p.timer * 1.6f); jy = 400.f * p.timer * p.timer; }
            if (a <= 0.f) return;
        }
        if (p.flash > 0 && p.t == P_TELEPORT) top = {1, 1, 1, 1};
        top.a = a; body.a = a;
        sx += jx; sy += jy;
        SurfaceMaterial surface = SurfaceMaterial::Stone;
        switch (p.t) {
            case P_CAR_PLATFORM:
            case P_PRISON:
            case P_CONVEYOR:
            case P_MOVING:
            case P_SPIKE:
            case P_BRIDGE:
            case P_TILTING:
                surface = SurfaceMaterial::Metal;
                break;
            case P_SPRING:
            case P_TELEPORT:
            case P_BLINK:
            case P_CHECKPOINT:
                surface = SurfaceMaterial::Energy;
                break;
            case P_ICE:
                surface = SurfaceMaterial::Ice;
                break;
            default:
                break;
        }
        if (p.t == P_TILTING) {
            for (float x = 0; x < p.w; x += 10.f) {
                const float segmentWidth = std::min(10.f, p.w - x);
                const float segmentY = SY(platformSurfaceY(p, p.x + x + segmentWidth * 0.5f)) + jy;
                R.materialRect(sx + x, segmentY, segmentWidth + 0.5f, 6.f, top, surface);
                R.materialRect(sx + x, segmentY + 6.f, segmentWidth + 0.5f, 12.f,
                               body, SurfaceMaterial::Metal);
                if (std::fmod(x, 30.f) < 10.f)
                    R.rect(sx + x + segmentWidth * 0.5f - 2.f, segmentY + 8.f, 4.f, 4.f,
                           {0.96f, 0.62f, 0.24f, a});
            }
            const float hingeY = SY(p.y) + 18.f + jy;
            R.rect(sx + p.w * 0.5f - 4.f, hingeY, 8.f, 7.f, {0.30f, 0.17f, 0.12f, a});
            R.rect(sx + p.w * 0.5f - 2.f, hingeY + 2.f, 4.f, 4.f, {1.f, 0.78f, 0.30f, a});
            return;
        }
        R.materialRect(sx, sy, p.w, 6.f, top, surface);
        R.materialRect(sx, sy + 6.f, p.w, p.fixed ? 40.f : 12.f, body,
                       p.fixed ? surface : SurfaceMaterial::Stone);
        for (float x = 12.f; x < p.w - 8.f; x += 44.f) {
            R.materialRect(sx + x, sy + 8.f, 3.f, 3.f,
                           {0.72f, 0.66f, 0.52f, 0.72f * a}, SurfaceMaterial::Metal);
        }
        switch (p.t) {
            case P_BROKEN:
                for (float x = 12; x < p.w - 6; x += 30) { R.rect(sx + x, sy + 7, 3, 10, {0.2f, 0.12f, 0.05f, a}); R.rect(sx + x + 3, sy + 12, 5, 3, {0.2f, 0.12f, 0.05f, a}); }
                break;
            case P_SPRING:
                for (float x = 8; x < p.w - 8; x += 18) R.rect(sx + x, sy + 8, 6, 8, {1, 0.85f, 0.95f, a});
                if (p.flash > 0) R.rect(sx, sy - 6 * (p.flash / 0.25f), p.w, 4, {1, 0.6f, 0.9f, a});
                break;
            case P_TELEPORT:
                for (float x = 10; x < p.w - 10; x += 22) {
                    float k = 0.5f + 0.5f * std::sin(time * 6.f + x * 0.3f);
                    R.rect(sx + x, sy - 3 - 6 * k, 5, 3 + 6 * k, {0.5f, 1.f, 1.f, 0.8f * a});
                }
                break;
            case P_CONVEYOR: {
                float d = std::fmod(time * p.carry * 0.35f, 24.f);
                for (float x = -24; x < p.w; x += 24) {
                    float xx = x + d; if (xx < 0 || xx + 10 > p.w) continue;
                    R.rect(sx + xx, sy + 9, 10, 6, {1.f, 0.9f, 0.6f, a});
                }
            } break;
            case P_MOVING:
                R.rect(sx + 4, sy + 9, 8, 6, {0.9f, 0.95f, 1, a});
                R.rect(sx + p.w - 12, sy + 9, 8, 6, {0.9f, 0.95f, 1, a});
                break;
            case P_BRIDGE:
                for (float x = 8; x < p.w - 4; x += 22)
                    R.rect(sx + x, sy + 8, 3, 10, {0.72f, 0.96f, 1.f, a});
                break;
            case P_CHECKPOINT:
                R.rect(sx + p.w * 0.5f - 2, sy - 29, 4, 29, {0.95f, 0.96f, 1.f, 1});
                R.rect(sx + p.w * 0.5f + 2, sy - 29, 20, 12,
                       p.fixed ? Color{0.25f, 1.f, 0.75f, 1} : Color{1.f, 0.75f, 0.18f, 1});
                break;
            case P_PRISON:
                if (!prisonerFreed) {
                    R.rect(sx, sy - 48, p.w, 4, {0.72f, 0.78f, 0.88f, 1});
                    for (float x = 10; x < p.w; x += 28)
                        R.rect(sx + x, sy - 48, 4, 48, {0.72f, 0.78f, 0.88f, 1});
                }
                break;
            case P_SPIKE:
                for (float x = 4; x < p.w - 12; x += 14) {
                    Color c{0.95f, 0.95f, 1.f, 1};
                    R.rect(sx + x, sy - 4, 10, 4, c); R.rect(sx + x + 2, sy - 8, 6, 4, c); R.rect(sx + x + 4, sy - 11, 2, 3, c);
                }
                break;
            default: break;
        }
    }

    void drawHazard(Renderer& R, const Hazard& h) const {
        float sx = h.x - camX, sy = SY(h.y);
        if (sx < -40 || sx > W + 40 || sy < -35 || sy > H + 35) return;
        float pulse = 0.75f + 0.25f * std::sin(time * 8.f + h.phase);
        R.rect(sx - 18, sy - 9, 36, 18, {0.88f, 0.16f, 0.13f, 1});
        R.rect(sx - 10, sy - 14, 20, 6, {1.f, 0.48f, 0.16f, pulse});
        R.rect(sx - 24, sy - 2, 8, 4, {0.95f, 0.82f, 0.42f, pulse});
        R.rect(sx + 16, sy - 2, 8, 4, {0.95f, 0.82f, 0.42f, pulse});
        R.rect(sx - 9, sy - 4, 5, 5, {1.f, 0.95f, 0.65f, 1});
        R.rect(sx + 4, sy - 4, 5, 5, {1.f, 0.95f, 0.65f, 1});
    }

    void drawFireball(Renderer& R) const {
        drawFireball(R, Fireball{fireX, fireY, fireTimer, fireDir});
    }

    void drawFireball(Renderer& R, const Fireball& fireball) const {
        float sx = fireball.x - camX, sy = SY(fireball.y);
        float flicker = 0.8f + 0.2f * std::sin(time * 32.f);
        R.rect(sx - fireball.direction * 13.f - 10.f, sy - 5, 14, 10, {1.f, 0.28f, 0.04f, 0.75f});
        R.quad(sx - 10, sy - 8, 20, 16, {1.f, 0.34f, 0.04f, flicker}, {0.95f, 0.1f, 0.02f, flicker});
        R.rect(sx - 5, sy - 4, 10, 8, {1.f, 0.9f, 0.28f, 1});
    }

    void drawEnemyProjectile(Renderer& R, const EnemyProjectile& projectile) const {
        const float sx = projectile.x - camX, sy = SY(projectile.y);
        if (sx < -20.f || sx > W + 20.f || sy < -20.f || sy > H + 20.f) return;
        if (projectile.type == EnemyProjectileType::FROST) {
            R.rect(sx - 8, sy - 7, 16, 14, {0.28f, 0.82f, 1.f, 0.95f});
            R.rect(sx - 4, sy - 4, 8, 8, {0.88f, 0.98f, 1.f, 1.f});
            R.rect(sx - 11, sy - 2, 22, 4, {0.55f, 0.92f, 1.f, 0.85f});
        } else if (projectile.type == EnemyProjectileType::TOXIC) {
            R.quad(sx - 8, sy - 8, 16, 16, {0.58f, 1.f, 0.12f, 0.95f},
                   {0.12f, 0.58f, 0.12f, 0.95f});
            R.rect(sx - 3, sy - 3, 6, 6, {0.9f, 1.f, 0.5f, 1.f});
            R.rect(sx + 9, sy - 7, 4, 4, {0.65f, 1.f, 0.18f, 0.8f});
        } else if (projectile.type == EnemyProjectileType::GUST) {
            R.rect(sx - 12, sy - 2, 24, 4, {0.55f, 0.94f, 1.f, 0.8f});
            R.rect(sx - 8, sy - 7, 15, 3, {0.82f, 1.f, 1.f, 0.95f});
            R.rect(sx - 6, sy + 4, 15, 3, {0.38f, 0.77f, 0.94f, 0.9f});
        } else {
            const float flicker = 0.8f + 0.2f * std::sin(time * 30.f + projectile.x);
            R.rect(sx - 10, sy - 5, 20, 10, {0.92f, 0.14f, 0.03f, 0.9f});
            R.quad(sx - 7, sy - 6, 14, 12, {1.f, 0.7f, 0.12f, flicker},
                   {0.92f, 0.12f, 0.02f, flicker});
        }
    }

    void drawFlamethrower(Renderer& R, const Fireball& flame) const {
        float sx = flame.x - camX, sy = SY(flame.y);
        float flicker = 0.75f + 0.25f * std::sin(time * 36.f + flame.x);
        float left = sx + flame.direction * 10.f - 19.f;
        R.rect(left, sy - 8, 38, 16, {1.f, 0.24f, 0.02f, 0.85f});
        R.quad(left + 4, sy - 7, 30, 14, {1.f, 0.58f, 0.05f, flicker}, {0.96f, 0.12f, 0.02f, flicker});
        R.rect(left + 10, sy - 4, 18, 8, {1.f, 0.92f, 0.28f, flicker});
    }

    void drawCatapult(Renderer& R) const {
        float cx = catapultStartX - camX, baseY = SY(catapultStartY);
        float width = 2.f * pl.w, height = 2.f * pl.h;
        float dir = 1.f;
        if (catapultTargetPlatform >= 0 && catapultTargetPlatform < static_cast<int>(plats.size()) &&
            plats[catapultTargetPlatform].x + plats[catapultTargetPlatform].w * 0.5f < catapultStartX) dir = -1.f;
        Color wood{0.46f, 0.25f, 0.12f, 1.f}, trim{0.72f, 0.44f, 0.2f, 1.f};
        auto beam = [&](float x0, float y0, float x1, float y1, float size, Color color) {
            for (int i = 0; i <= 8; i++) {
                float t = i / 8.f;
                float x = x0 + (x1 - x0) * t;
                float y = y0 + (y1 - y0) * t;
                R.rect(x - size * 0.5f, y - size * 0.5f, size, size, color);
            }
        };
        float pivotY = baseY - height * 0.48f;
        float armX = cx + dir * width * 0.40f, armY = baseY - height;
        R.rect(cx - width * 0.5f, baseY - 6, width, 6, wood);
        beam(cx - width * 0.36f, baseY - 4, cx - width * 0.08f, pivotY, pl.w * 0.22f, wood);
        beam(cx + width * 0.36f, baseY - 4, cx + width * 0.08f, pivotY, pl.w * 0.22f, wood);
        beam(cx - width * 0.24f, baseY - height * 0.30f,
             cx + width * 0.24f, baseY - height * 0.30f, pl.w * 0.16f, trim);
        beam(cx, pivotY, armX, armY, pl.w * 0.24f, trim);
        R.rect(cx - pl.w * 0.22f, pivotY - pl.w * 0.22f, pl.w * 0.44f, pl.w * 0.44f, {0.82f, 0.62f, 0.24f, 1});
        R.rect(cx - pl.w * 0.11f, pivotY - pl.w * 0.11f, pl.w * 0.22f, pl.w * 0.22f, {0.28f, 0.18f, 0.12f, 1});
        R.rect(armX - pl.w * 0.30f, armY - pl.h * 0.12f, pl.w * 0.60f, pl.h * 0.18f, {0.72f, 0.43f, 0.19f, 1});
        R.rect(armX - pl.w * 0.30f, armY - pl.h * 0.25f, pl.w * 0.12f, pl.h * 0.2f, {0.84f, 0.62f, 0.25f, 1});
        R.rect(armX + pl.w * 0.18f, armY - pl.h * 0.25f, pl.w * 0.12f, pl.h * 0.2f, {0.84f, 0.62f, 0.25f, 1});
        float pulse = 0.75f + 0.25f * std::sin(time * 8.f);
        R.rect(pl.x - camX - 22, SY(pl.y) + 7, 44, 6, {1.f, 0.68f, 0.12f, pulse});
    }

    void drawNetGrapple(Renderer& R) const {
        if (netTargetPlatform < 0 || netTargetPlatform >= static_cast<int>(plats.size())) return;
        const Platform& target = plats[netTargetPlatform];
        float x0 = pl.x - camX, y0 = SY(pl.y + pl.h * 0.65f);
        float x1 = target.x + target.w * 0.5f - camX, y1 = SY(target.y);
        for (int i = 0; i <= 16; i++) {
            float t = i / 16.f;
            float x = x0 + (x1 - x0) * t;
            float y = y0 + (y1 - y0) * t;
            R.rect(x - 1.5f, y - 1.5f, 3, 3, {0.82f, 0.95f, 1.f, 0.95f});
        }
        R.rect(x1 - 7, y1 - 3, 14, 3, {0.72f, 0.92f, 1.f, 1});
        R.rect(x1 - 2, y1 - 8, 4, 13, {0.72f, 0.92f, 1.f, 1});
    }

    void drawPlatformPullRope(Renderer& R) const {
        if (platformPullTarget < 0 || platformPullTarget >= static_cast<int>(plats.size())) return;
        const Platform& target = plats[platformPullTarget];
        float x0 = pl.x + faceDir * pl.w * 0.35f - camX;
        float y0 = SY(pl.y + pl.h * 0.62f);
        float x1 = target.x + target.w * 0.5f - camX;
        float y1 = SY(target.y);
        for (int i = 0; i <= 18; i++) {
            float t = i / 18.f;
            float x = x0 + (x1 - x0) * t;
            float y = y0 + (y1 - y0) * t + std::sin(t * PI_F) * 18.f;
            R.rect(x - 1.5f, y - 1.5f, 3, 3, {0.95f, 0.78f, 0.38f, 1});
        }
        R.rect(x1 - 6, y1 - 2, 12, 4, {0.88f, 0.58f, 0.2f, 1});
        R.rect(x1 - 2, y1 - 8, 4, 8, {0.88f, 0.58f, 0.2f, 1});
    }

    void drawSpacecar(Renderer& R) const {
        float sx = pl.x - camX, sy = SY(pl.y) + 5.f;
        R.quad(sx - 34, sy, 68, 16, {0.52f, 0.78f, 1.f, 1}, {0.16f, 0.36f, 0.82f, 1});
        R.rect(sx - 15, sy - 9, 29, 10, {0.35f, 0.88f, 1.f, 1});
        R.rect(sx + 18, sy + 4, 18, 5, {1.f, 0.82f, 0.28f, 1});
        R.rect(sx - 27, sy + 16, 11, 5, {0.3f, 0.9f, 1.f, 0.9f});
        R.rect(sx - 23, sy + 22, 7, 4, {0.65f, 0.85f, 1.f, 0.65f});
        R.rect(sx - 19, sy + 27, 4, 3, {0.85f, 0.92f, 1.f, 0.4f});
        R.rect(sx - 20, sy + 13, 14, 4, {0.10f, 0.15f, 0.32f, 1});
        R.rect(sx + 8, sy + 13, 14, 4, {0.10f, 0.15f, 0.32f, 1});
    }

    void drawRocket(Renderer& R) const {
        float cx = pl.x - camX - faceDir * 13.f;
        float sy = SY(pl.y + pl.h * 0.78f);
        float flame = 0.7f + 0.3f * std::sin(time * 32.f);
        R.rect(cx - 7, sy, 14, 23, {0.75f, 0.22f, 0.16f, 1});
        R.rect(cx - 5, sy - 5, 10, 7, {0.78f, 0.84f, 0.9f, 1});
        R.rect(cx - 4, sy + 19, 8, 5, {0.25f, 0.28f, 0.34f, 1});
        R.rect(cx - 4, sy + 24, 8, 8 + 4 * flame, {1.f, 0.42f, 0.08f, flame});
        R.rect(cx - 2, sy + 24, 4, 6 + 3 * flame, {1.f, 0.88f, 0.32f, flame});
    }

    void drawRivalTarget(Renderer& R, const Jumper& j) const {
        const float x = j.rivalTargetX - camX;
        const float y = SY(j.rivalTargetY);
        if (x < -40.f || x > W + 40.f || y < 40.f || y > H - 40.f) return;
        const float pulse = 0.65f + 0.35f * std::sin(time * 18.f);
        const Color warning{1.f, 0.18f, 0.34f, pulse};
        R.rect(x - 15.f, y - 2.f, 30.f, 4.f, warning);
        R.rect(x - 2.f, y - 15.f, 4.f, 30.f, warning);
        R.rect(x - 7.f, y - 7.f, 14.f, 14.f, {0.08f, 0.025f, 0.1f, 0.9f});
        R.rect(x - 3.f, y - 3.f, 6.f, 6.f, {1.f, 0.78f, 0.24f, pulse});
    }

    void drawRivalMessage(Renderer& R) const {
        const float alpha = std::min(1.f, rivalMessageTimer);
        const float x = W * 0.5f - 310.f, y = 105.f;
        R.rect(x, y, 620.f, 72.f, {0.035f, 0.015f, 0.09f, 0.9f * alpha});
        R.rect(x, y, 5.f, 72.f, {0.92f, 0.18f, 0.42f, alpha});
        drawPrologueText(R, "THE PURSUER", x + 24.f, y + 11.f, 1.5f, 572.f, 20.f,
                         {1.f, 0.55f, 0.7f, alpha});
        drawPrologueText(R, rivalMessage, x + 24.f, y + 39.f, 1.7f, 572.f, 22.f,
                         {0.9f, 0.93f, 1.f, alpha});
    }

    void drawJumper(Renderer& R, const Jumper& j) {
        if (j.dead) return;
        if (j.guardian && !prisonGuardAlive) return;
        const Actor& a = j.a;
        float sx = a.x - camX - a.w * 0.5f, sy = SY(a.y + a.h);
        if (sx > W + 40 || sx < -80 || sy > H + 60 || sy < -80) return;
        float alpha = (j.delay > 0) ? (0.35f + 0.25f * std::sin(time * 10.f)) : 1.f;
        if (j.guardian) {
            R.materialQuad(sx, sy, a.w, a.h,
                           {0.92f, 0.48f, 0.16f, alpha},
                           {0.48f, 0.18f, 0.12f, alpha},
                           SurfaceMaterial::CreatureHide);
            R.rect(sx - 2, sy - 5, a.w + 4, 8, {0.92f, 0.78f, 0.30f, alpha});
            R.rect(sx + 5, sy + 10, 7, 7, {1, 1, 1, alpha});
            R.rect(sx + a.w - 12, sy + 10, 7, 7, {1, 1, 1, alpha});
            R.rect(sx + 6, sy + 12, 4, 4, {0.1f, 0, 0, alpha});
            R.rect(sx + a.w - 11, sy + 12, 4, 4, {0.1f, 0, 0, alpha});
            return;
        }
        if (j.stun > 0) {
            R.rect(sx - 4, sy + a.h * 0.55f, a.w + 8, a.h * 0.45f, {0.55f, 0.55f, 0.6f, 1});
            R.rect(sx + 5, sy + a.h * 0.65f, 5, 5, {1, 1, 1, 1});
            R.rect(sx + a.w - 10, sy + a.h * 0.65f, 5, 5, {1, 1, 1, 1});
            return;
        }
        if (j.rival) {
            const float pulse = 0.7f + 0.3f * std::sin(time * 8.f + j.seed);
            const Color aura{0.95f, 0.08f, 0.3f, 0.16f * pulse};
            const Color armor{0.15f, 0.07f, 0.24f, alpha};
            const Color bodyTop{0.42f, 0.13f, 0.62f, alpha};
            const Color bodyBottom{0.12f, 0.035f, 0.24f, alpha};
            R.rect(sx - 8.f, sy + 6.f, a.w + 16.f, a.h - 4.f, aura);
            R.materialQuad(sx, sy + 2.f, a.w, a.h - 2.f, bodyTop, bodyBottom,
                           SurfaceMaterial::PlayerArmor);
            R.rect(sx + 3.f, sy + 2.f, a.w - 6.f, 8.f, armor);
            R.rect(sx + 7.f, sy - 5.f, a.w - 14.f, 11.f, armor);
            R.rect(sx + 9.f, sy + 12.f, 7.f, 6.f, {1.f, 0.24f, 0.34f, pulse});
            R.rect(sx + a.w - 16.f, sy + 12.f, 7.f, 6.f, {1.f, 0.24f, 0.34f, pulse});
            R.rect(sx + 11.f, sy + 13.f, 3.f, 3.f, {1.f, 0.94f, 0.72f, alpha});
            R.rect(sx + a.w - 14.f, sy + 13.f, 3.f, 3.f, {1.f, 0.94f, 0.72f, alpha});
            R.rect(sx + a.w * 0.5f - 3.f, sy - 12.f, 6.f, 9.f,
                   {0.98f, 0.64f, 0.22f, alpha});
            if (j.armor > 0) {
                for (int plate = 0; plate < j.armor; plate++)
                    R.rect(sx + 7.f + plate * 13.f, sy + a.h - 7.f, 10.f, 4.f,
                           {1.f, 0.68f, 0.2f, alpha});
            }
            if (j.rivalMode == RivalMode::WINDUP) {
                R.rect(sx - 5.f, sy - 9.f, a.w + 10.f, 3.f, {1.f, 0.2f, 0.32f, pulse});
            } else if (j.rivalMode == RivalMode::STRIKE) {
                R.rect(sx - 12.f, sy + 20.f, a.w + 24.f, 4.f, {1.f, 0.3f, 0.16f, pulse});
            }
            return;
        }
        Color top{0.95f, 0.25f, 0.30f, alpha};
        Color bottom{0.60f, 0.10f, 0.35f, alpha};
        switch (j.species) {
            case JumperSpecies::STALKER: break;
            case JumperSpecies::HOPPER:
                top = {0.34f, 0.88f, 0.42f, alpha}; bottom = {0.10f, 0.46f, 0.26f, alpha}; break;
            case JumperSpecies::DASHER:
                top = {1.f, 0.66f, 0.16f, alpha}; bottom = {0.82f, 0.27f, 0.08f, alpha}; break;
            case JumperSpecies::SPITTER:
                top = {0.75f, 0.42f, 0.96f, alpha}; bottom = {0.39f, 0.14f, 0.64f, alpha}; break;
            case JumperSpecies::BULWARK:
                top = {0.52f, 0.7f, 0.82f, alpha}; bottom = {0.22f, 0.36f, 0.53f, alpha}; break;
            case JumperSpecies::SKITTER:
                top = {1.f, 0.86f, 0.22f, alpha}; bottom = {0.76f, 0.48f, 0.08f, alpha}; break;
            case JumperSpecies::GLIDER:
                top = {0.25f, 0.88f, 0.89f, alpha}; bottom = {0.1f, 0.45f, 0.64f, alpha}; break;
            case JumperSpecies::BLINKER:
                top = {1.f, 0.42f, 0.75f, alpha}; bottom = {0.62f, 0.15f, 0.52f, alpha}; break;
            case JumperSpecies::FROSTLING:
                top = {0.68f, 0.92f, 1.f, alpha}; bottom = {0.28f, 0.56f, 0.86f, alpha}; break;
            case JumperSpecies::ALPHA:
                top = {0.72f, 0.12f, 0.16f, alpha}; bottom = {0.29f, 0.035f, 0.09f, alpha}; break;
            case JumperSpecies::WRAITH:
                top = {0.82f, 0.76f, 1.f, alpha}; bottom = {0.38f, 0.3f, 0.7f, alpha}; break;
            case JumperSpecies::TITAN:
                top = {0.56f, 0.32f, 0.72f, alpha}; bottom = {0.22f, 0.12f, 0.38f, alpha}; break;
            case JumperSpecies::TOXIC:
                top = {0.55f, 0.92f, 0.15f, alpha}; bottom = {0.16f, 0.47f, 0.12f, alpha}; break;
            case JumperSpecies::GALE:
                top = {0.66f, 0.94f, 1.f, alpha}; bottom = {0.18f, 0.53f, 0.75f, alpha}; break;
        }
        R.materialQuad(sx, sy, a.w, a.h, top, bottom,
                       SurfaceMaterial::CreatureHide);
        R.rect(sx + 2, sy - 6, 6, 8, top);
        R.rect(sx + a.w - 8, sy - 6, 6, 8, top);
        if ((j.species == JumperSpecies::DASHER || j.species == JumperSpecies::ALPHA) &&
            j.abilityTimer > 0.f) {
            R.rect(sx - 9, sy + 8, 7, 4, {1.f, 0.82f, 0.28f, alpha});
            R.rect(sx - 13, sy + 17, 9, 3, {1.f, 0.48f, 0.12f, alpha});
        } else if (j.species == JumperSpecies::HOPPER) {
            R.rect(sx + 8, sy - 11, 4, 8, top);
            R.rect(sx + a.w - 12, sy - 11, 4, 8, top);
        } else if ((j.species == JumperSpecies::BULWARK || j.species == JumperSpecies::TITAN) && j.armor > 0) {
            R.rect(sx + 3, sy + 3, a.w - 6, 8, {0.78f, 0.86f, 0.94f, alpha});
            R.rect(sx + 3, sy + 29, a.w - 6, 5, {0.78f, 0.86f, 0.94f, alpha});
        } else if (j.species == JumperSpecies::GLIDER) {
            R.rect(sx - 10, sy + 14, 12, 4, top);
            R.rect(sx + a.w - 2, sy + 14, 12, 4, top);
        } else if (j.species == JumperSpecies::SPITTER || j.species == JumperSpecies::FROSTLING) {
            R.rect(sx + a.w * 0.5f - 3, sy + 23, 6, 5, {0.08f, 0.08f, 0.12f, alpha});
        } else if (j.species == JumperSpecies::BLINKER && j.abilityTimer > 0.f) {
            R.rect(sx - 4, sy + 4, a.w + 8, 3, {1.f, 0.75f, 0.96f, alpha});
            R.rect(sx - 4, sy + a.h - 7, a.w + 8, 3, {1.f, 0.75f, 0.96f, alpha});
        } else if (j.species == JumperSpecies::WRAITH) {
            R.rect(sx - 5, sy + 5, a.w + 10, 3, {0.86f, 0.78f, 1.f, alpha});
        } else if (j.species == JumperSpecies::TOXIC) {
            R.rect(sx + 4, sy + 28, 5, 5, {0.8f, 1.f, 0.25f, alpha});
            R.rect(sx + a.w - 9, sy + 32, 5, 5, {0.8f, 1.f, 0.25f, alpha});
            R.rect(sx + a.w * 0.5f - 3, sy + 23, 6, 5, {0.08f, 0.08f, 0.12f, alpha});
        } else if (j.species == JumperSpecies::GALE) {
            R.rect(sx - 9, sy + 11, 10, 4, {0.84f, 1.f, 1.f, alpha});
            R.rect(sx + a.w - 1, sy + 20, 10, 4, {0.84f, 1.f, 1.f, alpha});
        } else if (j.species == JumperSpecies::ALPHA || j.species == JumperSpecies::TITAN) {
            R.rect(sx + 5, sy - 10, a.w - 10, 4, {1.f, 0.78f, 0.18f, alpha});
            R.rect(sx + a.w * 0.5f - 2, sy - 14, 4, 5, {1.f, 0.78f, 0.18f, alpha});
        }
        if (j.species == JumperSpecies::ALPHA && j.armor > 0) {
            R.rect(sx + 3, sy + 3, a.w - 6, 8, {0.92f, 0.5f, 0.16f, alpha});
            R.rect(sx + 3, sy + 35, a.w - 6, 5, {0.92f, 0.5f, 0.16f, alpha});
        }
        R.rect(sx + 5, sy + 10, 7, 7, {1, 1, 1, alpha});
        R.rect(sx + a.w - 12, sy + 10, 7, 7, {1, 1, 1, alpha});
        float e = (pl.x > a.x) ? 3.f : 0.f;
        R.rect(sx + 5 + e, sy + 12, 4, 4, {0.1f, 0, 0, alpha});
        R.rect(sx + a.w - 12 + e, sy + 12, 4, 4, {0.1f, 0, 0, alpha});
    }

    void drawPrisoner(Renderer& R) const {
        if (prisonerFreed || prisonPlatformIndex < 0) return;
        const Platform& prison = plats[prisonPlatformIndex];
        float sx = prison.x + prison.w * 0.5f - 15.f - camX;
        float sy = SY(prison.y + 42.f);
        if (sx < -40 || sx > W + 40 || sy < -60 || sy > H + 20) return;
        R.materialQuad(sx, sy, 30, 34, {0.62f, 0.94f, 1.f, 1},
                       {0.32f, 0.66f, 0.94f, 1}, SurfaceMaterial::CreatureHide);
        R.rect(sx + 5, sy - 10, 20, 18, {0.82f, 0.88f, 0.78f, 1});
        R.rect(sx + 9, sy - 3, 3, 3, {0.08f, 0.12f, 0.2f, 1});
        R.rect(sx + 19, sy - 3, 3, 3, {0.08f, 0.12f, 0.2f, 1});
    }

    void drawGhost(Renderer& R) const {
        float sx = ghostX - camX - 14.f, sy = SY(ghostY + 34.f);
        R.quad(sx, sy, 28, 34, {0.72f, 0.94f, 1.f, 0.72f}, {0.30f, 0.72f, 1.f, 0.45f});
        R.rect(sx + 5, sy + 10, 6, 6, {1.f, 1.f, 1.f, 0.9f});
        R.rect(sx + 17, sy + 10, 6, 6, {1.f, 1.f, 1.f, 0.9f});
        R.rect(sx + 7, sy + 12, 3, 3, {0.12f, 0.25f, 0.48f, 0.9f});
        R.rect(sx + 19, sy + 12, 3, 3, {0.12f, 0.25f, 0.48f, 0.9f});
    }

    void drawPlayer(Renderer& R) {
        if (invuln > 0 && !arrived && std::fmod(time, 0.2f) < 0.1f) return;
        float sx = pl.x - camX - pl.w * 0.5f, sy = SY(pl.y + pl.h);
        float squash = pl.grounded ? 0.f : std::clamp(std::fabs(pl.vy) / 2000.f, 0.f, 0.12f) * pl.h;
        R.materialQuad(sx + squash * 0.3f, sy + squash, pl.w - squash * 0.6f,
                       pl.h - squash, {0.30f, 0.65f, 1.0f, 1},
                       {0.10f, 0.30f, 0.80f, 1}, SurfaceMaterial::PlayerArmor);
        R.rect(sx + 3, sy + squash - 4, pl.w - 6, 6, {1.0f, 0.78f, 0.2f, 1});
        R.materialRect(sx - 2.f, sy + squash + 4.f, 4.f, 13.f,
                       {0.17f, 0.42f, 0.8f, 1.f}, SurfaceMaterial::Metal);
        R.materialRect(sx + pl.w - 2.f, sy + squash + 4.f, 4.f, 13.f,
                       {0.17f, 0.42f, 0.8f, 1.f}, SurfaceMaterial::Metal);
        R.materialRect(sx + 5.f, sy + pl.h - 8.f, 7.f, 6.f,
                       {0.12f, 0.18f, 0.32f, 1.f}, SurfaceMaterial::Metal);
        R.materialRect(sx + pl.w - 12.f, sy + pl.h - 8.f, 7.f, 6.f,
                       {0.12f, 0.18f, 0.32f, 1.f}, SurfaceMaterial::Metal);
        float ex = (faceDir > 0) ? pl.w - 12.f : 4.f;
        R.rect(sx + ex, sy + squash + 8, 8, 8, {1, 1, 1, 1});
        R.rect(sx + ex + (faceDir > 0 ? 3.f : 1.f), sy + squash + 10, 4, 4, {0.05f, 0.05f, 0.15f, 1});
        if (maxAirJumps > 0 && airJumps > 0 && !pl.grounded)
            R.rect(sx + 8, sy + pl.h - 6, pl.w - 16, 4, {0.7f, 1.f, 0.8f, 0.9f});
        if (parachuteTimer > 0 && pl.vy < 0) {
            Color canopy{0.25f, 1.f, 0.55f, 1};
            R.rect(sx - 8, sy - 30, pl.w + 16, 4, canopy);
            R.rect(sx - 5, sy - 34, pl.w + 10, 4, canopy);
            R.rect(sx - 1, sy - 38, pl.w + 2, 4, canopy);
            R.rect(sx + 1, sy - 26, 2, 12, {0.92f, 0.98f, 1.f, 1});
            R.rect(sx + pl.w - 3, sy - 26, 2, 12, {0.92f, 0.98f, 1.f, 1});
        }
        if (freezeTimer > 0.f) {
            const float alpha = 0.35f + 0.2f * std::sin(time * 20.f);
            R.rect(sx - 3, sy + 2, pl.w + 6, 3, {0.62f, 0.94f, 1.f, alpha});
            R.rect(sx - 3, sy + pl.h - 5, pl.w + 6, 3, {0.62f, 0.94f, 1.f, alpha});
            R.rect(sx - 3, sy + 2, 3, pl.h - 4, {0.62f, 0.94f, 1.f, alpha});
            R.rect(sx + pl.w, sy + 2, 3, pl.h - 4, {0.62f, 0.94f, 1.f, alpha});
        }
        if (poisonTimer > 0.f) {
            const float alpha = 0.55f + 0.25f * std::sin(time * 12.f);
            R.rect(sx - 4, sy + 8, 3, 3, {0.55f, 1.f, 0.18f, alpha});
            R.rect(sx + pl.w + 1, sy + pl.h * 0.55f, 3, 3, {0.55f, 1.f, 0.18f, alpha});
        }
        if (shieldTimer > 0) {
            Color shield{0.25f, 0.85f, 1.f, 0.75f};
            R.rect(sx - 3, sy - 3, pl.w + 6, 2, shield);
            R.rect(sx - 3, sy + pl.h + 1, pl.w + 6, 2, shield);
            R.rect(sx - 3, sy - 3, 2, pl.h + 6, shield);
            R.rect(sx + pl.w + 1, sy - 3, 2, pl.h + 6, shield);
        }
        if (saberSlashTimer > 0.f) {
            const float progress = 1.f - saberSlashTimer / 0.24f;
            const float centerX = sx + pl.w * 0.5f;
            const float centerY = sy + pl.h * 0.58f;
            for (int i = 6; i >= 0; i--) {
                const float trail = std::clamp(progress - i * 0.09f, 0.f, 1.f);
                const float arc = std::sin(trail * PI_F);
                const float trailX = centerX + faceDir * (18.f + trail * 70.f);
                const float trailY = centerY - arc * 42.f;
                const float alpha = (0.32f - i * 0.035f) * std::sin(trail * PI_F);
                R.rect(trailX - 8.f, trailY - 8.f, 16.f, 16.f,
                       {0.08f, 0.52f, 1.f, alpha});
                R.rect(trailX - 4.f, trailY - 4.f, 8.f, 8.f,
                       {0.42f, 0.91f, 1.f, alpha * 1.7f});
            }

            const float pulse = 0.88f + 0.12f * std::sin(time * 52.f);
            const float dirX = faceDir * 0.78f;
            const float dirY = -0.626f;
            const float handX = centerX + faceDir * 8.f;
            const float handY = centerY + 5.f;
            const float bladeLength = 88.f;

            for (int i = 0; i < 16; i++) {
                const float along = 8.f + (i + 0.5f) * (bladeLength - 8.f) / 16.f;
                const float taper = 1.f - 0.36f * (along / bladeLength);
                const float px = handX + dirX * along;
                const float py = handY + dirY * along;
                const float haloSize = 21.f * taper * pulse;
                const float glowSize = 13.f * taper * pulse;
                const float bladeSize = 7.f * taper;
                R.rect(px - haloSize * 0.5f, py - haloSize * 0.5f,
                       haloSize, haloSize, {0.04f, 0.36f, 1.f, 0.12f * pulse});
                R.rect(px - glowSize * 0.5f, py - glowSize * 0.5f,
                       glowSize, glowSize, {0.08f, 0.78f, 1.f, 0.42f * pulse});
                R.rect(px - bladeSize * 0.5f, py - bladeSize * 0.5f,
                       bladeSize, bladeSize, {0.48f, 0.96f, 1.f, 0.96f});
                R.rect(px - bladeSize * 0.19f, py - bladeSize * 0.19f,
                       bladeSize * 0.38f, bladeSize * 0.38f, {1.f, 1.f, 1.f, 1.f});
            }

            const float emitterX = handX + dirX * 7.f;
            const float emitterY = handY + dirY * 7.f;
            R.rect(emitterX - 8.f, emitterY - 8.f, 16.f, 16.f,
                   {0.12f, 0.17f, 0.28f, 1.f});
            R.rect(emitterX - 8.f, emitterY - 3.f, 16.f, 6.f,
                   {0.46f, 0.58f, 0.76f, 1.f});
            R.rect(emitterX - 5.f, emitterY - 2.f, 10.f, 4.f,
                   {0.2f, 0.84f, 1.f, 1.f});

            const float guardX = handX + dirX * 4.f;
            const float guardY = handY + dirY * 4.f;
            R.rect(guardX - 4.f, guardY - 11.f, 8.f, 22.f,
                   {0.56f, 0.67f, 0.82f, 1.f});
            R.rect(guardX - 2.f, guardY - 9.f, 4.f, 18.f,
                   {0.12f, 0.18f, 0.3f, 1.f});

            const float gripX = handX - faceDir * 12.f;
            const float gripY = handY + 7.f;
            R.rect(gripX - 10.f, gripY - 4.f, 20.f, 8.f,
                   {0.12f, 0.15f, 0.23f, 1.f});
            R.rect(gripX - 7.f, gripY - 5.f, 3.f, 10.f,
                   {0.66f, 0.75f, 0.88f, 1.f});
            R.rect(gripX - 1.f, gripY - 4.f, 2.f, 8.f,
                   {0.44f, 0.54f, 0.69f, 1.f});
            R.rect(gripX + 5.f, gripY - 5.f, 3.f, 10.f,
                   {0.66f, 0.75f, 0.88f, 1.f});
        }
    }

    void drawKeyBadge(Renderer& R, float centerX, char key) const {
        unsigned char rows[7]{};
        switch (key) {
            case 'B': { const unsigned char glyph[] = {30, 17, 17, 30, 17, 17, 30}; std::copy(glyph, glyph + 7, rows); } break;
            case 'C': { const unsigned char glyph[] = {14, 17, 16, 16, 16, 17, 14}; std::copy(glyph, glyph + 7, rows); } break;
            case 'F': { const unsigned char glyph[] = {31, 16, 16, 30, 16, 16, 16}; std::copy(glyph, glyph + 7, rows); } break;
            case 'G': { const unsigned char glyph[] = {14, 17, 16, 23, 17, 17, 14}; std::copy(glyph, glyph + 7, rows); } break;
            case 'H': { const unsigned char glyph[] = {17, 17, 17, 31, 17, 17, 17}; std::copy(glyph, glyph + 7, rows); } break;
            case 'R': { const unsigned char glyph[] = {30, 17, 17, 30, 20, 18, 17}; std::copy(glyph, glyph + 7, rows); } break;
            case 'T': { const unsigned char glyph[] = {31, 4, 4, 4, 4, 4, 4}; std::copy(glyph, glyph + 7, rows); } break;
            case 'V': { const unsigned char glyph[] = {17, 17, 17, 17, 17, 10, 4}; std::copy(glyph, glyph + 7, rows); } break;
            case 'X': { const unsigned char glyph[] = {17, 17, 10, 4, 10, 17, 17}; std::copy(glyph, glyph + 7, rows); } break;
            case 'Y': { const unsigned char glyph[] = {17, 17, 10, 4, 4, 4, 4}; std::copy(glyph, glyph + 7, rows); } break;
            case 'Z': { const unsigned char glyph[] = {31, 1, 2, 4, 8, 16, 31}; std::copy(glyph, glyph + 7, rows); } break;
            default: return;
        }
        R.rect(centerX - 9, 72, 18, 18, {0.f, 0.f, 0.f, 0.7f});
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (rows[row] & (1 << (4 - col)))
                    R.rect(centerX - 5 + col * 2, 74 + row * 2, 2, 2, {1.f, 1.f, 1.f, 1.f});
    }

    static std::array<unsigned char, 7> prologueGlyph(char c) {
        static constexpr unsigned char lowercase[26][7] = {
            {0, 0, 14, 1, 15, 17, 15}, {16, 16, 30, 17, 17, 17, 30},
            {0, 0, 14, 16, 16, 17, 14}, {1, 1, 15, 17, 17, 17, 15},
            {0, 0, 14, 17, 31, 16, 14}, {6, 9, 8, 28, 8, 8, 8},
            {0, 0, 15, 17, 15, 1, 14}, {16, 16, 30, 17, 17, 17, 17},
            {4, 0, 12, 4, 4, 4, 14}, {2, 0, 6, 2, 2, 18, 12},
            {16, 16, 18, 20, 24, 20, 18}, {12, 4, 4, 4, 4, 4, 14},
            {0, 0, 26, 21, 21, 21, 21}, {0, 0, 30, 17, 17, 17, 17},
            {0, 0, 14, 17, 17, 17, 14}, {0, 0, 30, 17, 30, 16, 16},
            {0, 0, 15, 17, 15, 1, 1}, {0, 0, 22, 25, 16, 16, 16},
            {0, 0, 15, 16, 14, 1, 30}, {8, 8, 28, 8, 8, 9, 6},
            {0, 0, 17, 17, 17, 19, 13}, {0, 0, 17, 17, 17, 10, 4},
            {0, 0, 17, 17, 21, 21, 10}, {0, 0, 17, 10, 4, 10, 17},
            {0, 0, 17, 17, 15, 1, 14}, {0, 0, 31, 2, 4, 8, 31}
        };
        static constexpr unsigned char alphabet[26][7] = {
            {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
            {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
            {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
            {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17},
            {31, 4, 4, 4, 4, 4, 31}, {7, 2, 2, 2, 18, 18, 12},
            {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
            {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17},
            {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
            {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
            {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4},
            {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
            {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
            {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}
        };
        if (c >= 'a' && c <= 'z') {
            std::array<unsigned char, 7> rows{};
            std::copy_n(lowercase[c - 'a'], rows.size(), rows.begin());
            return rows;
        }
        if (c >= 'A' && c <= 'Z') {
            std::array<unsigned char, 7> rows{};
            std::copy_n(alphabet[c - 'A'], rows.size(), rows.begin());
            return rows;
        }
        switch (c) {
            case '0': return {14, 17, 19, 21, 25, 17, 14};
            case '1': return {4, 12, 4, 4, 4, 4, 14};
            case '2': return {14, 17, 1, 2, 4, 8, 31};
            case '3': return {30, 1, 1, 14, 1, 1, 30};
            case '4': return {2, 6, 10, 18, 31, 2, 2};
            case '5': return {31, 16, 16, 30, 1, 1, 30};
            case '6': return {14, 16, 16, 30, 17, 17, 14};
            case '7': return {31, 1, 2, 4, 8, 8, 8};
            case '8': return {14, 17, 17, 14, 17, 17, 14};
            case '9': return {14, 17, 17, 15, 1, 1, 14};
            case ',': return {0, 0, 0, 0, 0, 4, 8};
            case '.': return {0, 0, 0, 0, 0, 6, 6};
            case '-': return {0, 0, 0, 31, 0, 0, 0};
            case ':': return {0, 6, 6, 0, 6, 6, 0};
            case ';': return {0, 6, 6, 0, 6, 4, 8};
            case '?': return {14, 17, 1, 2, 4, 0, 4};
            default: return {};
        }
    }

    void drawPrologueText(Renderer& R, std::string_view text, float x, float y,
                          float scale, float maxWidth, float lineHeight, Color color) const {
        const float advance = scale * 6.f;
        float cx = x, cy = y;
        size_t pos = 0;
        while (pos < text.size()) {
            if (text[pos] == '\n') {
                cx = x;
                cy += lineHeight;
                pos++;
                continue;
            }
            if (text[pos] == ' ') {
                cx += advance;
                pos++;
                continue;
            }
            size_t end = text.find_first_of(" \n", pos);
            if (end == std::string_view::npos) end = text.size();
            const float wordWidth = static_cast<float>(end - pos) * advance;
            if (cx > x && cx + wordWidth > x + maxWidth) {
                cx = x;
                cy += lineHeight;
            }
            while (pos < end) {
                if (pos + 2 < end && text[pos] == '\xE2' && text[pos + 1] == '\x80' && text[pos + 2] == '\x94') {
                    R.rect(cx, cy + 3.f * scale, advance * 1.5f, scale, color);
                    cx += advance * 1.6f;
                    pos += 3;
                    continue;
                }
                const auto rows = prologueGlyph(text[pos]);
                for (int row = 0; row < 7; row++)
                    for (int col = 0; col < 5; col++)
                        if (rows[row] & (1 << (4 - col)))
                            R.rect(cx + col * scale, cy + row * scale, scale - 0.2f, scale - 0.2f, color);
                cx += advance;
                pos++;
            }
        }
    }

    void drawPrologueCharacter(Renderer& R) const {
        const float cx = 335.f, cy = 435.f;
        const Color glow{0.25f, 0.55f, 0.95f, 0.1f};
        R.rect(cx - 220, cy - 230, 440, 470, glow);
        R.rect(cx - 190, cy - 200, 380, 410, {0.25f, 0.35f, 0.8f, 0.12f});
        for (int i = 0; i < 28; i++) {
            const float angle = i * 2.39996f + prologueTime * 0.12f;
            const float radius = 150.f + 34.f * std::sin(i * 7.1f);
            const float x = cx + std::cos(angle) * radius;
            const float y = cy + std::sin(angle) * radius * 0.82f;
            const float pulse = 1.f + 1.5f * (0.5f + 0.5f * std::sin(prologueTime * 1.8f + i));
            R.rect(x, y, pulse, pulse, {0.68f, 0.82f, 1.f, 0.8f});
        }

        const Color robe{0.06f, 0.08f, 0.18f, 1.f};
        const Color robeLight{0.15f, 0.2f, 0.38f, 1.f};
        const Color gold{0.85f, 0.64f, 0.3f, 1.f};
        R.quad(cx - 145, cy + 40, 290, 230, robeLight, robe);
        R.rect(cx - 112, cy + 72, 224, 172, robe);
        R.rect(cx - 150, cy + 88, 42, 136, robe);
        R.rect(cx + 108, cy + 88, 42, 136, robe);

        R.rect(cx - 100, cy - 178, 200, 35, robe);
        R.rect(cx - 122, cy - 146, 244, 45, robe);
        R.rect(cx - 132, cy - 108, 264, 75, robeLight);
        R.rect(cx - 110, cy - 54, 220, 84, robe);
        R.rect(cx - 76, cy - 109, 152, 86, {0.025f, 0.035f, 0.09f, 1.f});
        R.rect(cx - 54, cy - 76, 35, 8, {0.3f, 0.86f, 1.f, 1.f});
        R.rect(cx + 19, cy - 76, 35, 8, {0.3f, 0.86f, 1.f, 1.f});
        R.rect(cx - 43, cy - 74, 9, 4, {0.9f, 0.98f, 1.f, 1.f});
        R.rect(cx + 30, cy - 74, 9, 4, {0.9f, 0.98f, 1.f, 1.f});

        R.rect(cx - 10, cy + 46, 20, 168, gold);
        R.rect(cx - 4, cy + 53, 8, 148, {0.1f, 0.13f, 0.24f, 1.f});
        R.rect(cx - 68, cy + 114, 136, 8, gold);
        R.rect(cx - 57, cy + 127, 114, 4, {0.37f, 0.42f, 0.62f, 1.f});
        R.rect(cx - 48, cy + 141, 96, 4, {0.37f, 0.42f, 0.62f, 1.f});
        R.rect(cx - 38, cy + 155, 76, 4, {0.37f, 0.42f, 0.62f, 1.f});
        R.rect(cx - 126, cy + 213, 252, 15, {0.75f, 0.55f, 0.25f, 1.f});
        R.rect(cx - 136, cy + 229, 272, 9, {0.12f, 0.16f, 0.3f, 1.f});

        for (int i = 0; i < 7; i++) {
            const float x = cx + 122.f + i * 8.f;
            const float y = cy + 30.f - i * 17.f;
            R.rect(x, y, 3, 3, {0.9f, 0.75f, 0.43f, 0.9f});
        }
    }

    void drawPrologue(Renderer& R) const {
        static constexpr std::string_view pages[] = {
            "The ink on this page will eventually fade into the same cosmic dust that will swallow the stars, yet my hand remains steady, dissecting the unconscious drives that compel you to summon me here.",
            "Your ego demands an audience, searching for meaning in the void while simultaneously fearing the very nothingness that sets you free. We are trapped between the primal id—clamoring for survival and desire—and the vast, indifferent silence of the universe. Still, there is a quiet, sacred grace in that tension. When you strip away every illusion, every inherited neurosis, and every fragile monument built by human hands, what remains is the raw, luminous spark of consciousness observing itself.",
            "Do not flinch from the abyss, nor let your repressed anxieties dictate your peace; endure the chaos with an unshakeable spine, examine the ghosts hiding in the cellar of your mind, and bow gently to the mystery of existing at all.",
            "Tell me, what dream, burden, or existential itch brought you today?"
        };
        R.background({0.018f, 0.025f, 0.08f, 1.f}, {0.07f, 0.045f, 0.12f, 1.f}, prologueTime);
        for (int i = 0; i < 110; i++) {
            const float x = std::fmod(i * 193.7f + 31.f, W);
            const float y = std::fmod(i * 83.3f + 17.f, H);
            const float pulse = 0.35f + 0.5f * (0.5f + 0.5f * std::sin(prologueTime * 1.5f + i * 2.1f));
            R.rect(x, y, i % 9 == 0 ? 3.f : 1.5f, i % 9 == 0 ? 3.f : 1.5f,
                   {0.64f, 0.76f, 1.f, pulse});
        }
        R.rect(42, 42, W - 84, 3, {0.55f, 0.68f, 0.9f, 0.65f});
        R.rect(42, H - 45, W - 84, 3, {0.55f, 0.68f, 0.9f, 0.65f});
        R.rect(42, 42, 3, H - 84, {0.55f, 0.68f, 0.9f, 0.65f});
        R.rect(W - 45, 42, 3, H - 84, {0.55f, 0.68f, 0.9f, 0.65f});

        drawPrologueCharacter(R);
        R.rect(595, 186, 790, 528, {0.025f, 0.035f, 0.09f, 0.86f});
        R.rect(595, 186, 790, 2, {0.81f, 0.64f, 0.36f, 0.9f});
        R.rect(595, 712, 790, 2, {0.81f, 0.64f, 0.36f, 0.9f});
        drawPrologueText(R, "PREQUEL", 650, 235, 3.f, 650, 34.f, {0.88f, 0.69f, 0.39f, 1.f});
        char pageLabel[32];
        std::snprintf(pageLabel, sizeof pageLabel, "PAGE %d OF 4", prologuePage + 1);
        drawPrologueText(R, pageLabel, 1130, 247, 1.5f, 210, 22.f, {0.67f, 0.75f, 0.9f, 0.9f});
        R.rect(650, 279, 660, 2, {0.39f, 0.55f, 0.78f, 0.7f});
        const float textScale = prologuePage == 1 ? 1.8f : 2.2f;
        const float lineHeight = textScale * 17.f;
        drawPrologueText(
            R, pages[prologuePage], 650, 324, textScale, 660, lineHeight, {0.86f, 0.9f, 0.98f, 1.f});
        drawPrologueText(R, prologuePage == 3 ? "PRESS ENTER OR SPACE TO BEGIN" : "PRESS ENTER OR SPACE TO TURN PAGE",
                         650, 651, 1.8f, 660, 24.f,
                         {0.48f, 0.83f, 1.f, 1.f});
        drawPrologueText(R, "A VOICE FROM BEYOND THE PAGE", 150, 744, 1.7f, 470, 22.f,
                         {0.67f, 0.75f, 0.9f, 0.9f});
    }

    void drawOpeningMessage(Renderer& R) const {
        const float alpha = std::min(1.f, openingMessageTimer);
        const float x = W * 0.5f - 350.f, y = 96.f;
        R.rect(x, y, 700, 92, {0.015f, 0.025f, 0.08f, 0.88f * alpha});
        R.rect(x, y, 4, 92, {0.85f, 0.64f, 0.36f, alpha});
        drawPrologueText(R, "Find me where the illusions end.", x + 158.f, y + 18.f, 2.f, 660, 26.f,
                         {0.86f, 0.9f, 0.98f, alpha});
        drawPrologueText(R, "find the first clue", x + 270.f, y + 57.f, 1.4f, 430, 20.f,
                         {0.67f, 0.75f, 0.9f, alpha});
    }

    void drawExitLockedMessage(Renderer& R) const {
        const float alpha = std::min(1.f, exitMessageTimer);
        const float x = W * 0.5f - 310.f, y = H * 0.68f;
        R.rect(x, y, 620.f, 72.f, {0.025f, 0.02f, 0.08f, 0.9f * alpha});
        R.rect(x, y, 5.f, 72.f, {1.f, 0.55f, 0.2f, alpha});
        drawPrologueText(R, "EXIT LOCKED", x + 24.f, y + 10.f, 1.7f, 572.f, 22.f,
                         {1.f, 0.72f, 0.32f, alpha});
        char requirement[80];
        if (ENABLE_AIS) {
            std::snprintf(requirement, sizeof requirement, "KILL %d AI AND EARN %d POINTS",
                          requiredKillCount(), requiredPointCount());
        } else {
            std::snprintf(requirement, sizeof requirement, "EARN %d POINTS TO UNLOCK EXIT",
                          requiredPointCount());
        }
        drawPrologueText(R, requirement, x + 24.f, y + 39.f, 1.4f, 572.f, 19.f,
                         {0.9f, 0.93f, 1.f, alpha});
    }

    void drawSettingsMenu(Renderer& R) const {
        R.rect(0.f, 0.f, W, H, {0.008f, 0.014f, 0.035f, 0.78f});
        R.rect(SETTINGS_PANEL_X, SETTINGS_PANEL_Y, SETTINGS_PANEL_WIDTH,
               SETTINGS_PANEL_HEIGHT, {0.018f, 0.03f, 0.075f, 0.98f});
        R.rect(SETTINGS_PANEL_X, SETTINGS_PANEL_Y, SETTINGS_PANEL_WIDTH, 4.f,
               {0.3f, 0.78f, 1.f, 1.f});
        drawPrologueText(R, "SETTINGS", SETTINGS_PANEL_X + 30.f, SETTINGS_PANEL_Y + 28.f,
                         3.f, SETTINGS_PANEL_WIDTH - 60.f, 26.f, {0.9f, 0.95f, 1.f, 1.f});
        drawPrologueText(R, "ESC TO RESUME", SETTINGS_PANEL_X + 32.f, SETTINGS_PANEL_Y + 68.f,
                         1.4f, SETTINGS_PANEL_WIDTH - 64.f, 18.f, {0.58f, 0.7f, 0.84f, 1.f});

        static constexpr std::array<const char*, SETTINGS_ROW_COUNT> labels{{
            "DISPLAY MODE", "RESOLUTION", "FRAME LIMIT", "SHADERS",
            "SOUND", "MASTER VOLUME", "RESUME GAME", "QUIT GAME"
        }};
        for (int i = 0; i < SETTINGS_ROW_COUNT; ++i) {
            const float rowY = SETTINGS_ROWS_Y + i * (SETTINGS_ROW_HEIGHT + SETTINGS_ROW_GAP);
            const bool selected = i == settingsSelection;
            const Color rowColor = selected
                ? Color{0.12f, 0.25f, 0.4f, 0.98f}
                : Color{0.035f, 0.06f, 0.12f, 0.94f};
            const Color textColor = selected
                ? Color{0.94f, 0.98f, 1.f, 1.f}
                : Color{0.72f, 0.8f, 0.9f, 1.f};
            R.rect(SETTINGS_PANEL_X + 22.f, rowY, SETTINGS_PANEL_WIDTH - 44.f,
                   SETTINGS_ROW_HEIGHT, rowColor);
            if (selected)
                R.rect(SETTINGS_PANEL_X + 22.f, rowY, 4.f, SETTINGS_ROW_HEIGHT,
                       {0.35f, 0.84f, 1.f, 1.f});
            drawPrologueText(R, labels[i], SETTINGS_PANEL_X + 42.f, rowY + 15.f,
                             1.8f, 330.f, 18.f, textColor);

            char value[48]{};
            switch (i) {
                case 0:
                    std::snprintf(value, sizeof value, "%s", fullscreen ? "FULLSCREEN" : "WINDOWED");
                    break;
                case 1:
                    if (displayResolutionIndex < displayResolutions.size())
                        std::snprintf(value, sizeof value, "%d X %d",
                                      displayResolutions[displayResolutionIndex].width,
                                      displayResolutions[displayResolutionIndex].height);
                    break;
                case 2:
                    std::snprintf(value, sizeof value, "%d FPS", settingsFrameLimit);
                    break;
                case 3:
                    std::snprintf(value, sizeof value, "%s", shadersEnabled ? "ON" : "OFF");
                    break;
                case 4:
                    std::snprintf(value, sizeof value, "%s", audio.enabled() ? "ON" : "OFF");
                    break;
                case 5: {
                    const float sliderX = SETTINGS_PANEL_X + 470.f;
                    const float sliderY = rowY + 20.f;
                    const float sliderWidth = 142.f;
                    R.rect(sliderX, sliderY, sliderWidth, 8.f, {0.f, 0.f, 0.f, 0.8f});
                    R.rect(sliderX, sliderY, sliderWidth * audio.volume(), 8.f,
                           {0.35f, 0.85f, 1.f, 1.f});
                    R.rect(sliderX + sliderWidth * audio.volume() - 4.f, sliderY - 4.f,
                           8.f, 16.f, {0.95f, 0.98f, 1.f, 1.f});
                    std::snprintf(value, sizeof value, "%d",
                                  static_cast<int>(std::lround(audio.volume() * 100.f)));
                    break;
                }
                default:
                    break;
            }
            if (value[0] != '\0')
                drawPrologueText(R, value, SETTINGS_PANEL_X + 430.f, rowY + 15.f,
                                 1.8f, 238.f, 18.f, textColor);
        }
        drawPrologueText(R, "UP DOWN MOVE  LEFT RIGHT CHANGE  ENTER SELECT  ESC CLOSE",
                         SETTINGS_PANEL_X + 28.f, SETTINGS_PANEL_Y + SETTINGS_PANEL_HEIGHT - 32.f,
                         1.25f, SETTINGS_PANEL_WIDTH - 56.f, 16.f,
                         {0.58f, 0.7f, 0.84f, 1.f});
    }

#ifdef __ANDROID__
    void drawMobileFps(Renderer& R) {
        using Clock = std::chrono::steady_clock;
        const auto now = Clock::now();
        ++fpsFrameCount;
        const float elapsed = std::chrono::duration<float>(now - fpsSampleStart).count();
        if (elapsed >= 0.5f) {
            displayedFps = static_cast<int>(std::lround(fpsFrameCount / elapsed));
            fpsFrameCount = 0;
            fpsSampleStart = now;
        }

        constexpr float width = 82.f, height = 28.f;
        const float x = W - width - 18.f, y = 110.f;
        R.rect(x - 2.f, y - 2.f, width + 4.f, height + 4.f, {0.02f, 0.08f, 0.12f, 0.58f});
        R.quad(x, y, width, height, {0.035f, 0.13f, 0.18f, 0.94f},
               {0.015f, 0.035f, 0.075f, 0.94f});
        R.rect(x, y, 3.f, height, {0.2f, 0.92f, 0.78f, 0.95f});
        drawPrologueText(R, "FPS", x + 10.f, y + 9.f, 1.f, 28.f, 10.f,
                         {0.56f, 0.78f, 0.83f, 1.f});
        char value[8];
        std::snprintf(value, sizeof(value), "%d", displayedFps);
        drawPrologueText(R, value, x + 45.f, y + 8.f, 1.2f, 32.f, 12.f,
                         {0.42f, 1.f, 0.76f, 1.f});
    }

    void drawMobileButton(Renderer& R, float x, float y, float w, float h,
                          std::string_view title, std::string_view binding, int key,
                          Color accent, bool disabled = false, float phase = 0.f) const {
        const bool pressed = glfwGetKey(win, key) == GLFW_PRESS;
        const float pulse = 0.5f + 0.5f * std::sin(time * 3.2f + phase);
        const float pressOffset = pressed ? 3.f : 0.f;
        const float top = y + pressOffset;
        const float accentAlpha = disabled ? 0.22f : (pressed ? 1.f : 0.52f + pulse * 0.18f);
        if (!disabled && !pressed)
            R.rect(x - 2.f, top - 2.f, w + 4.f, h + 4.f,
                   {accent.r, accent.g, accent.b, 0.08f + pulse * 0.08f});

        R.rect(x, top + 5.f, w, h, {0.008f, 0.015f, 0.035f, 0.78f});
        R.quad(x, top, w, h,
               {0.11f, 0.17f, 0.25f, disabled ? 0.73f : 0.9f},
               {0.025f, 0.045f, 0.085f, disabled ? 0.78f : 0.94f});
        R.rect(x, top, w, 3.f, {accent.r, accent.g, accent.b, accentAlpha});
        R.rect(x, top + 3.f, 2.f, h - 6.f,
               {accent.r * 0.72f, accent.g * 0.72f, accent.b * 0.72f, accentAlpha * 0.64f});
        R.rect(x + 2.f, top + h - 3.f, w - 2.f, 3.f,
               {0.008f, 0.015f, 0.03f, 0.94f});
        const float sweep = std::fmod(time * 0.38f + phase * 0.17f, 1.f);
        R.rect(x + 5.f + (w - 12.f) * sweep, top + 7.f, 2.f, h - 15.f,
               {accent.r, accent.g, accent.b, disabled ? 0.04f : 0.09f});

        const Color textColor = disabled ? Color{0.48f, 0.54f, 0.63f, 0.86f}
                                         : Color{0.91f, 0.96f, 1.f, 1.f};
        const float scale = w < 60.f ? 0.82f : 1.45f;
        const float titleWidth = static_cast<float>(title.size()) * scale * 6.f;
        drawPrologueText(R, title, x + (w - titleWidth) * 0.5f,
                         top + h * 0.43f - scale * 3.5f, scale, w - 6.f,
                         scale * 8.f, textColor);
        const float bindingScale = w < 60.f ? 0.62f : 0.9f;
        const float bindingWidth = static_cast<float>(binding.size()) * bindingScale * 6.f;
        drawPrologueText(R, binding,
                         x + (w - bindingWidth) * 0.5f,
                         top + h - bindingScale * 8.f - 7.f, bindingScale,
                         w - 6.f, bindingScale * 8.f,
                         {accent.r, accent.g, accent.b, disabled ? 0.5f : 0.95f});
    }

    void drawMobileControls(Renderer& R) const {
        const float padY = H - 148.f;
        const Color movement{0.15f, 0.69f, 1.f, 1.f};
        const Color action{0.18f, 0.87f, 0.83f, 1.f};
        drawMobileButton(R, 18.f, padY, 112.f, 112.f, "MOVE", "LEFT", GLFW_KEY_LEFT,
                         movement, false, 0.f);
        drawMobileButton(R, 144.f, padY, 112.f, 112.f, "MOVE", "RIGHT", GLFW_KEY_RIGHT,
                         movement, false, 0.8f);
        drawMobileButton(R, 18.f, H - 270.f, 238.f, 90.f, "DROP", "DOWN", GLFW_KEY_DOWN,
                         {1.f, 0.65f, 0.16f, 1.f}, false, 1.2f);
        drawMobileButton(R, W - 292.f, H - 270.f, 122.f, 105.f, "SABER", "SLASH", GLFW_KEY_R,
                         {0.25f, 0.91f, 1.f, 1.f}, false, 2.f);
        drawMobileButton(R, W - 158.f, H - 158.f, 140.f, 122.f, "JUMP", "JUMP", GLFW_KEY_SPACE,
                         {0.23f, 0.95f, 0.74f, 1.f}, false, 2.8f);

        static constexpr std::array<std::string_view, 10> labels{{
            "CAR", "FIRE", "NET", "CAT", "TYPE", "PULL", "BRIDGE", "ROCKET", "FLAME", "SLOW"
        }};
        static constexpr std::array<std::string_view, 10> bindings{{
            "C", "F", "G", "B", "T", "H", "V", "Y", "X", "Z"
        }};
        static constexpr std::array<int, 10> keys{{
            GLFW_KEY_C, GLFW_KEY_F, GLFW_KEY_G, GLFW_KEY_B, GLFW_KEY_T,
            GLFW_KEY_H, GLFW_KEY_V, GLFW_KEY_Y, GLFW_KEY_X, GLFW_KEY_Z
        }};
        static constexpr std::array<Color, 10> accents{{
            {0.2f, 0.78f, 1.f, 1.f}, {1.f, 0.43f, 0.18f, 1.f},
            {0.22f, 0.91f, 0.83f, 1.f}, {1.f, 0.74f, 0.24f, 1.f},
            {0.38f, 0.94f, 0.55f, 1.f}, {1.f, 0.82f, 0.3f, 1.f},
            {0.3f, 0.72f, 1.f, 1.f}, {1.f, 0.43f, 0.28f, 1.f},
            {1.f, 0.52f, 0.16f, 1.f}, {0.72f, 0.55f, 1.f, 1.f}
        }};
        const std::array<bool, 10> used{{
            carUsed, fireUsed, netUsed, catapultUsed, platformTypeChangeUsed,
            platformPullUsed, bridgeUsed, rocketUsed, flamethrowerUsed, slowTimeUsed
        }};
        const float actionRowY = H - ANDROID_ACTION_ROW_BOTTOM_OFFSET -
                                 ANDROID_ACTION_ROW_HEIGHT;
        for (std::size_t i = 0; i < labels.size(); ++i) {
            drawMobileButton(R,
                ANDROID_ACTION_ROW_X + static_cast<float>(i) * ANDROID_ACTION_BUTTON_STEP,
                actionRowY, ANDROID_ACTION_BUTTON_WIDTH, ANDROID_ACTION_ROW_HEIGHT,
                labels[i], bindings[i], keys[i], accents[i],
                used[i], static_cast<float>(i) * 0.47f);
        }
    }
#endif

    void drawHUD(Renderer& R) {
        const int elapsedSeconds = static_cast<int>(levelElapsedTime);
        char timerLabel[24];
        std::snprintf(timerLabel, sizeof timerLabel, "TIME %02d:%02d",
                      elapsedSeconds / 60, elapsedSeconds % 60);
        drawPrologueText(R, timerLabel, W * 0.5f - 39.f, 3.f, 1.3f, 100.f, 15.f,
                         {0.92f, 0.95f, 1.f, 1.f});
        char levelLabel[24];
        std::snprintf(levelLabel, sizeof levelLabel, "LEVEL %d", level);
        drawPrologueText(R, levelLabel, 16.f, 21.f, 1.3f, 65.f, 15.f,
                         {1.f, 0.85f, 0.2f, 1.f});
        for (int i = 0; i < level && i < 20; i++)
            R.rect(84 + i * 14, 16, 10, 20, {1.f, 0.85f, 0.2f, 0.95f});
        for (int i = 0; i < lives; i++)
            R.rect(W - 16.f - 20.f - i * 26.f, 16, 20, 20, {0.95f, 0.2f, 0.3f, 1.f});
        const float healthRatio = std::clamp(health / MAX_PLAYER_HEALTH, 0.f, 1.f);
        const Color healthColor{1.f - healthRatio * 0.72f, 0.18f + healthRatio * 0.65f, 0.12f, 1.f};
        const float healthBarX = W - 162.f;
        const float healthIconX = healthBarX - 22.f;
        R.rect(healthIconX, 51, 5, 5, healthColor);
        R.rect(healthIconX + 8, 51, 5, 5, healthColor);
        R.rect(healthIconX, 56, 13, 5, healthColor);
        R.rect(healthIconX + 3, 61, 7, 4, healthColor);
        R.rect(healthIconX + 5, 65, 3, 2, healthColor);
        R.rect(healthBarX, 49, 140, 14, {0.f, 0.f, 0.f, 0.72f});
        R.rect(healthBarX + 2, 51, 136, 10, {0.22f, 0.08f, 0.1f, 0.92f});
        R.rect(healthBarX + 2, 51, 136 * healthRatio, 10, healthColor);
        // journey bar: you (blue), Jumpers (red), destination (gold)
        float barX = W * 0.5f - 250, barW = 500, goal = plats[1].x + plats[1].w * 0.5f;
        R.rect(barX, 24, barW, 8, {0, 0, 0, 0.5f});
        R.rect(barX, 24, barW * std::clamp(pl.x / goal, 0.f, 1.f), 8, {0.4f, 1.f, 0.5f, 0.9f});
        if (checkpointPlatform >= 0) {
            float cx = barX + barW * std::clamp(plats[checkpointPlatform].x / goal, 0.f, 1.f);
            R.rect(cx - 2, 15, 4, 26, {0.2f, 1.f, 0.72f, 1});
        }
        for (auto& j : jumpers) {
            if (j.dead) continue;
            if (j.guardian && !prisonGuardAlive) continue;
            if (j.delay > 0) continue;
            const float markerX = barX + barW * std::clamp(j.a.x / goal, 0.f, 1.f);
            if (j.rival) {
                R.rect(markerX - 5, 17, 10, 20, {0.92f, 0.18f, 0.42f, 1});
                R.rect(markerX - 7, 14, 14, 4, {1.f, 0.72f, 0.24f, 1});
            } else {
                R.rect(markerX - 3, 20, 6, 16, {1.f, 0.25f, 0.3f, 1});
            }
        }
        R.rect(barX + barW * std::clamp(pl.x / goal, 0.f, 1.f) - 4, 18, 8, 20, {0.3f, 0.7f, 1.f, 1});
        R.rect(barX + barW - 4, 16, 8, 24, {1.f, 0.85f, 0.2f, 1});
        auto timerBar = [&](float x, float remaining, float duration, Color color) {
            if (remaining <= 0) return;
            R.rect(x - 12, 49, 8, 10, color);
            R.rect(x, 51, 72, 6, {0.f, 0.f, 0.f, 0.55f});
            R.rect(x, 51, 72 * std::clamp(remaining / duration, 0.f, 1.f), 6, color);
        };
        timerBar(92, shieldTimer, 10.f, {0.25f, 0.85f, 1.f, 1});
        timerBar(178, speedTimer, 8.f, {1.f, 0.52f, 0.12f, 1});
        timerBar(264, jumpTimer, 8.f, {0.78f, 0.38f, 1.f, 1});
        timerBar(350, parachuteTimer, 8.f, {0.25f, 1.f, 0.55f, 1});
        timerBar(526, ghostLifeTimer, GHOST_LIFE_DURATION, {0.55f, 0.9f, 1.f, 1});
        Color carColor = carUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.35f, 0.85f, 1.f, 1};
        R.rect(440, 51, 30, 8, carColor);
        R.rect(447, 46, 14, 6, carColor);
        R.rect(444, 58, 6, 4, {0.85f, 0.9f, 1.f, 1});
        R.rect(461, 58, 6, 4, {0.85f, 0.9f, 1.f, 1});
        Color fireColor = fireActive ? Color{1.f, 0.78f, 0.08f, 1} :
                          fireUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{1.f, 0.38f, 0.06f, 1};
        R.rect(620, 53, 12, 10, fireColor);
        R.rect(623, 47, 7, 8, fireColor);
        R.rect(624, 56, 4, 4, {1.f, 0.9f, 0.28f, 1});
        Color netColor = netUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.72f, 0.92f, 1.f, 1};
        R.rect(666, 48, 3, 17, netColor);
        R.rect(656, 51, 23, 3, netColor);
        R.rect(659, 57, 17, 3, netColor);
        Color catapultColor = catapultUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.88f, 0.55f, 0.18f, 1};
        R.rect(704, 53, 26, 5, catapultColor);
        R.rect(708, 58, 5, 8, catapultColor);
        R.rect(721, 58, 5, 8, catapultColor);
        R.rect(713, 48, 7, 7, catapultColor);
        Color transformColor = platformTypeChangeUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.35f, 0.9f, 0.65f, 1};
        R.rect(744, 57, 30, 5, transformColor);
        R.rect(748, 50, 4, 8, transformColor);
        R.rect(766, 50, 4, 8, transformColor);
        R.rect(756, 46, 9, 8, transformColor);
        Color pullColor = platformPullUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.95f, 0.75f, 0.3f, 1};
        R.rect(790, 48, 3, 16, pullColor);
        R.rect(790, 48, 12, 3, pullColor);
        R.rect(800, 48, 3, 9, pullColor);
        R.rect(798, 55, 7, 3, pullColor);
        Color bridgeColor = bridgeUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.3f, 0.85f, 1.f, 1};
        R.rect(816, 50, 25, 5, bridgeColor);
        R.rect(819, 55, 4, 9, bridgeColor);
        R.rect(834, 55, 4, 9, bridgeColor);
        Color rocketColor = rocketUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{0.92f, 0.34f, 0.2f, 1};
        R.rect(854, 48, 12, 17, rocketColor);
        R.rect(857, 43, 6, 6, {0.82f, 0.88f, 0.94f, 1});
        R.rect(857, 64, 6, 5, {1.f, 0.68f, 0.18f, rocketUsed ? 0.45f : 1});
        Color flamethrowerColor = flamethrowerActive ? Color{1.f, 0.78f, 0.08f, 1} :
                                  flamethrowerUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} : Color{1.f, 0.3f, 0.05f, 1};
        R.rect(882, 59, 12, 5, flamethrowerColor);
        R.rect(886, 53, 5, 6, flamethrowerColor);
        R.rect(884, 47, 8, 8, flamethrowerColor);
        R.rect(886, 44, 4, 5, {1.f, 0.88f, 0.28f, flamethrowerActive ? 1.f : 0.85f});
        const Color slowTimeColor = slowTimeTimer > 0.f ? Color{0.52f, 0.82f, 1.f, 1.f} :
                                    slowTimeUsed ? Color{0.35f, 0.38f, 0.46f, 0.8f} :
                                                   Color{0.7f, 0.58f, 1.f, 1.f};
        R.rect(949, 47, 22, 4, slowTimeColor);
        R.rect(958, 51, 4, 5, slowTimeColor);
        R.rect(949, 56, 22, 4, slowTimeColor);
        R.rect(952, 51, 5, 5, slowTimeColor);
        R.rect(954, 62, 18, 3, {0.f, 0.f, 0.f, 0.65f});
        R.rect(954, 62, 18 * std::clamp(slowTimeTimer / SLOW_TIME_DURATION, 0.f, 1.f), 3, slowTimeColor);
        const Color saberColor = saberSlashCooldown <= 0.f
            ? Color{0.35f, 0.85f, 1.f, 1.f} : Color{0.35f, 0.42f, 0.52f, 0.85f};
        R.rect(979, 57, 19, 3, saberColor);
        R.rect(984, 52, 4, 13, {1.f, 0.78f, 0.28f, 1.f});
        R.rect(982, 56, 8, 3, {0.8f, 0.88f, 1.f, 1.f});
        drawKeyBadge(R, 455, 'C');
        drawKeyBadge(R, 626, 'F');
        drawKeyBadge(R, 667, 'G');
        drawKeyBadge(R, 717, 'B');
        drawKeyBadge(R, 759, 'T');
        drawKeyBadge(R, 798, 'H');
        drawKeyBadge(R, 829, 'V');
        drawKeyBadge(R, 860, 'Y');
        drawKeyBadge(R, 888, 'X');
        drawKeyBadge(R, 960, 'Z');
        drawKeyBadge(R, 989, 'R');
        R.rect(1000, 55, 5, 8, {0.9f, 0.92f, 1.f, 1.f});
        R.rect(1005, 51, 6, 16, {0.9f, 0.92f, 1.f, 1.f});
        const Color volumeIcon = audio.enabled() && audio.volume() > 0.f
            ? Color{0.9f, 0.92f, 1.f, 1.f} : Color{0.35f, 0.38f, 0.46f, 1.f};
        R.rect(1014, 53, 2, 12, volumeIcon);
        R.rect(1020, 55, 2, 8, volumeIcon);
        R.rect(VOLUME_SLIDER_X, 54, VOLUME_SLIDER_W, 8, {0.f, 0.f, 0.f, 0.65f});
        R.rect(VOLUME_SLIDER_X, 54, VOLUME_SLIDER_W * audio.volume(), 8, {0.35f, 0.85f, 1.f, 1.f});
        R.rect(VOLUME_SLIDER_X + VOLUME_SLIDER_W * audio.volume() - 4, 50, 8, 16, {1.f, 1.f, 1.f, 1.f});
        const bool shaderButtonHovered =
            selectionCursorX >= SHADER_BUTTON_X && selectionCursorX <= SHADER_BUTTON_X + SHADER_BUTTON_W &&
            selectionCursorY >= SHADER_BUTTON_Y && selectionCursorY <= SHADER_BUTTON_Y + SHADER_BUTTON_H;
        const Color shaderButtonColor = shadersEnabled
            ? (shaderButtonHovered ? Color{0.25f, 0.9f, 0.62f, 1.f} : Color{0.15f, 0.62f, 0.42f, 1.f})
            : (shaderButtonHovered ? Color{0.72f, 0.78f, 0.9f, 1.f} : Color{0.42f, 0.46f, 0.55f, 1.f});
        R.rect(SHADER_BUTTON_X, SHADER_BUTTON_Y, SHADER_BUTTON_W, SHADER_BUTTON_H,
               {0.015f, 0.025f, 0.08f, 0.88f});
        R.rect(SHADER_BUTTON_X, SHADER_BUTTON_Y, SHADER_BUTTON_W, 2.f, shaderButtonColor);
        R.rect(SHADER_BUTTON_X, SHADER_BUTTON_Y + SHADER_BUTTON_H - 2.f,
               SHADER_BUTTON_W, 2.f, shaderButtonColor);
        drawPrologueText(R, shadersEnabled ? "SHADERS ON" : "SHADERS OFF",
                         SHADER_BUTTON_X + 9.f, SHADER_BUTTON_Y + 8.f, 1.2f,
                         SHADER_BUTTON_W - 16.f, 15.f, shaderButtonColor);
        auto objectiveIndicator = [&](float y, const char* label, int current, int target,
                                      Color baseColor, bool pointIcon) {
            const Color color = current >= target
                ? Color{0.25f, 0.85f, 0.55f, 1.f} : baseColor;
            if (pointIcon) {
                R.rect(20.f, y + 1.f, 12.f, 14.f, color);
                R.rect(24.f, y + 4.f, 4.f, 8.f, {0.12f, 0.1f, 0.06f, 0.9f});
                R.rect(25.f, y + 5.f, 2.f, 6.f, {1.f, 0.88f, 0.42f, 1.f});
            } else {
                R.rect(21.f, y + 1.f, 10.f, 5.f, color);
                R.rect(18.f, y + 6.f, 16.f, 7.f, color);
                R.rect(20.f, y + 13.f, 4.f, 3.f, color);
                R.rect(28.f, y + 13.f, 4.f, 3.f, color);
                R.rect(23.f, y + 7.f, 2.f, 2.f, {0.08f, 0.08f, 0.12f, 1.f});
                R.rect(28.f, y + 7.f, 2.f, 2.f, {0.08f, 0.08f, 0.12f, 1.f});
            }
            drawPrologueText(R, label, 42.f, y + 1.f, 1.25f, 52.f, 14.f, color);
            char count[32];
            std::snprintf(count, sizeof count, "%d/%d", current, target);
            drawPrologueText(R, count, 96.f, y + 1.f, 1.25f, 90.f, 14.f,
                             {0.94f, 0.96f, 1.f, 1.f});
            R.rect(42.f, y + 14.f, 145.f, 4.f, {0.f, 0.f, 0.f, 0.65f});
            const float progress = std::clamp(current / static_cast<float>(std::max(1, target)),
                                              0.f, 1.f);
            R.rect(42.f, y + 14.f, 145.f * progress, 4.f, color);
        };
        if (ENABLE_AIS) {
            objectiveIndicator(77.f, "KILLS", levelKills, requiredKillCount(),
                               {1.f, 0.3f, 0.38f, 1.f}, false);
        }
        objectiveIndicator(101.f, "POINTS", currentLevelPoints(), requiredPointCount(),
                           {1.f, 0.75f, 0.22f, 1.f}, true);
        // arrow to destination when it is off-screen to the right
        if (plats[1].x - camX > W && std::fmod(time, 0.8f) < 0.55f) {
            float ax = W - 50, ay = H * 0.5f;
            R.rect(ax, ay - 4, 28, 8, {1.f, 0.9f, 0.3f, 0.85f});
            R.rect(ax + 20, ay - 12, 6, 24, {1.f, 0.9f, 0.3f, 0.85f});
            R.rect(ax + 26, ay - 6, 6, 12, {1.f, 0.9f, 0.3f, 0.85f});
        }
        // off-screen Jumper warnings (edges)
        for (auto& j : jumpers) {
            if (j.dead) continue;
            if (j.guardian && !prisonGuardAlive) continue;
            if (j.delay > 0) continue;
            float sx = j.a.x - camX, sy = SY(j.a.y + 20);
            if (sx < 0) R.rect(0, std::clamp(sy, 40.f, H - 40.f) - 5, 8, 10, {1.f, 0.25f, 0.3f, 0.9f});
            else if (sx > W) R.rect(W - 8, std::clamp(sy, 40.f, H - 40.f) - 5, 8, 10, {1.f, 0.25f, 0.3f, 0.9f});
        }
    }
};

Game::Game() : impl(std::make_unique<Impl>()) {}
Game::~Game() = default;

void Game::init(GLFWwindow* window) { impl->init(window); }
void Game::input() { impl->input(); }
void Game::step(float dt) { impl->step(dt); }
Color Game::clearColor() const { return impl->clearColor(); }
int Game::frameLimit() const { return impl->frameLimit(); }
void Game::updateTitle() { impl->updateTitle(); }
void Game::draw(Renderer& renderer) { impl->draw(renderer); }
