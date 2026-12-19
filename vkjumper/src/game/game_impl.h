#pragma once
#include "game.h"
#include "audio.h"
#include "mythic_campaign.h"
#include "mythic_realm_codex.h"
#include "mythic_bestiary.h"
#include "mythic_dialogue_bank.h"
#include "mythic_quest_archive.h"
#include "mythic_scene_director.h"
#include "mythic_landmark_gallery.h"
#include "mythic_ending_archive.h"
#include "mythic_memory_bond.h"
#include "player_roster.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#ifdef __ANDROID__
#include <chrono>
#endif
#include <limits>
#include <random>
#include <string>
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
static constexpr float WH = 2450.f;        // world height (world y is up)
static constexpr float CEIL_Y = WH - 18.f; // spikes
static constexpr float LAVA_Y = 12.f;      // lava top
static constexpr float SAFE_Y = 200.f;     // height of start/destination islands
static constexpr float PLATFORM_ROW_GAP_MIN = 95.f;
static constexpr float PLATFORM_ROW_GAP_MAX = 105.f;
static constexpr float ISLAND_W = 420.f;
static constexpr float SEG_W = 633.f;      // width of one platform column
static constexpr float COLUMN_EDGE_GAP = 80.f;
static constexpr int PER = 23;             // platforms per column
static constexpr float PI_F = 3.14159265f;
static constexpr int FEATURE_CHARGES_PER_LEVEL = 3;
static constexpr float BACKGROUND_PARALLAX_X = 0.14f;
static constexpr float BACKGROUND_PARALLAX_Y = 0.10f;
static constexpr float GHOST_LIFE_DURATION = 15.f;
static constexpr float MAX_PLAYER_HEALTH = 100.f;
static constexpr float JUMPER_DAMAGE_RATE = 40.f;
static constexpr float HAZARD_DAMAGE_RATE = 30.f;
static constexpr float SPIKE_DAMAGE_RATE = 62.f;
static constexpr float PURSUIT_ZONE_WARNING = 8.f;
static constexpr float PURSUIT_ZONE_SPEED = 12.f;
static constexpr float PURSUIT_ZONE_DAMAGE = 14.f;
static constexpr float KILL_COMBO_WINDOW = 3.f;
static constexpr int MAX_KILL_COMBO_POPUPS = 12;
static constexpr float ENEMY_CONTACT_SLOP = 2.5f;
static constexpr float ENEMY_PUSH_SPEED = 26.f;
static constexpr float FLOW_MAX = 100.f;
static constexpr float FLOW_MOVE_GAIN = 9.f;
static constexpr float FLOW_DECAY = 11.f;
static constexpr float FLOW_SURGE_DURATION = 6.f;
static constexpr float FLOW_SURGE_MULTIPLIER = 1.5f;
static constexpr float ADRENALINE_THRESHOLD = 0.35f;
static constexpr float ADRENALINE_MULTIPLIER = 1.25f;
static constexpr float OVERDRIVE_DURATION = 5.f;
static constexpr float OVERDRIVE_MULTIPLIER = 1.25f;
static constexpr float OVERDRIVE_FLOW_MULTIPLIER = 1.5f;
static constexpr int OVERDRIVE_COMBO_STEP = 5;
static constexpr float AETHER_MOTE_LIFETIME = 9.f;
static constexpr float AETHER_MOTE_MAGNET_RADIUS = 128.f;
static constexpr float AETHER_MOTE_PICKUP_RADIUS = 24.f;
static constexpr float SLOW_TIME_DURATION = 5.f;
static constexpr float SLOW_TIME_SCALE = 0.25f;
static constexpr float AIRBORNE_ROLL_DURATION = 0.58f;
static constexpr float TORNADO_SPIN_SPEED = 4.f * PI_F;
static constexpr bool SHOW_PREQUEL = false;
static constexpr bool ENABLE_AIS = true;

enum PType { P_NORMAL, P_CAR_PLATFORM, P_PRISON, P_BROKEN, P_SPRING, P_TELEPORT, P_ICE, P_CONVEYOR, P_BLINK, P_SPIKE, P_MOVING, P_CHECKPOINT, P_BRIDGE, P_TILTING };
enum class PlatformAction { NONE, SWEEPER, TURRET, GEYSER, FAN, SPIKES, CRUSHER, ORBITER, PENDULUM, VORTEX };
enum PowerType { POWER_NONE, POWER_SHIELD, POWER_SPEED, POWER_JUMP, POWER_PARACHUTE, POWER_HEALTH };
enum class ChestRewardType { COINS, GEMS, POWERUP, EXTRA_LIFE };
enum class KeyAction : std::size_t {
    LEFT, RIGHT, JUMP, DROP, SABER, CAR, FIRE, FLAME, NET, CATAPULT,
    PULL, BRIDGE, ROCKET, PLATFORM, SLOW, COUNT
};
enum class PlayerPose { IDLE, RUN, RISING, FALLING, HURT, DEAD };

struct Platform {
    float x = 0, y = 0, oldY = 0, w = 100;  // y = top surface
    float tilt = 0, oldTilt = 0, tiltVelocity = 0;
    PType t = P_NORMAL;
    float baseX = 0, amp = 0, spd = 1, phase = 0;
    float dx = 0, carry = 0;
    float timer = 0, tcool = 0, flash = 0, alpha = 1.f;
    int state = 0, setpieceSlot = 0; // broken: 0 ok, 1 cracking, 2 fallen
    int seg = -1;             // column index (-1 = fixed island)
    PowerType power = POWER_NONE;
    PowerType chestPower = POWER_NONE;
    bool fixed = false, stood = false, solid = true, coin = false, gem = false;
    bool questRelic = false;
    bool hasBuilding = false;
    bool hasChest = false, chestOpened = false;
    ChestRewardType chestReward = ChestRewardType::COINS;
    int chestAmount = 0;
    float chestOffset = 0.f, chestOpenTimer = 0.f;
    float landPulse = 0.f;   // short landing/activation pulse, 1 -> 0
    bool teleportSpent = false; // one-use portal pair: both pads go inert after a warp

    // Living-ruin machinery mounted on some ordinary platforms. These are
    // deliberately separate from PType so a platform can keep its normal,
    // readable walkable silhouette while still carrying a moving threat or a
    // launch vent.
    PlatformAction action = PlatformAction::NONE;
    int actionState = 0;       // turret: 0 idle, 1 charging
    bool actionLeft = false;   // turret anchor / sweep starting side
    float actionPhase = 0.f;
    float actionTimer = 0.f;
    float actionCooldown = 0.f;
    float actionFlash = 0.f;
};

struct Actor {
    float x = 0, y = 0;  // x = centre, y = feet
    float vx = 0, vy = 0;
    float w = 28, h = 40;
    bool grounded = false;
    int ground = -1;
    float drop = 0;
};

struct PatrolEnemy {
    Actor a;
    float minX = 0, maxX = 0, speed = 80.f, turnFlash = 0;
    float netThrowTimer = 0.f;
    int platform = -1, direction = 1;
    bool dead = false, netCaptured = false, netThrown = false;
};

enum class JumperSpecies {
    STALKER, HOPPER, DASHER, SPITTER, BULWARK,
    SKITTER, GLIDER, BLINKER, FROSTLING, ALPHA, WRAITH, TITAN, TOXIC, GALE, BEE
};

enum class RivalMode { HUNT, WINDUP, STRIKE, RECOVER };

struct Jumper {
    Actor a;
    float delay = 0, stun = 0, seed = 0, abilityCooldown = 0, abilityTimer = 0, shotCooldown = 0;
    float spawnX = 0, spawnY = 0, respawnTimer = 0;
    float rivalTimer = 0, rivalCooldown = 0, rivalTargetX = 0, rivalTargetY = 0;
    float netThrowTimer = 0.f;
    int armor = 0, spawnPlatform = -1, spawnArmor = 0;
    int recoveryPlatform = -1, recoveryJumpsRemaining = 3;
    JumperSpecies species = JumperSpecies::STALKER;
    RivalMode rivalMode = RivalMode::HUNT;
    bool guardian = false, rival = false, rivalIntercept = false, dead = false, playerKilled = false;
    bool netCaptured = false, netThrown = false;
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

enum class WorldArtStyle : int {
    FantasyAdventure,
    AncientCivilizations,
    StylizedNature,
    GothicFantasy,
    FuturisticSciFi,
    ArcaneDreamscape
};

static constexpr int WORLD_ART_STYLE_COUNT = 6;

struct ScreenResolution {
    int width;
    int height;
    int refreshRate;
};

struct Hazard {
    float x = 0, y = 0, baseX = 0, amp = 0, speed = 1, phase = 0;
};

struct PursuitZone {
    float frontX = 0.f;
    float warningTimer = PURSUIT_ZONE_WARNING;
};

struct Fireball {
    float x = 0, y = 0, lifetime = 0;
    int direction = 1;
    float speed = 900.f;
};

enum class EnemyProjectileType { FIRE, FROST, TOXIC, GUST, RUNE };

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

struct ImpactShockwave {
    float x = 0, y = 0, age = 0, duration = 0.42f, strength = 0, maxRadius = 150.f;
};

struct PlatformParticle {
    float x = 0, y = 0, vx = 0, vy = 0;
    float age = 0, lifetime = 0, size = 0;
    float gravity = -200.f;
    bool streak = false;
    Color color{};
};

struct GrassCut {
    float x = 0, y = 0, expiresAt = 0;
};

struct FoliageParticle {
    float x = 0, y = 0, vx = 0, vy = 0, age = 0, lifetime = 0, size = 0;
    Color color{};
};

struct BoostParticle {
    float x = 0, y = 0, vx = 0, vy = 0;
    float age = 0, lifetime = 0, size = 0;
    bool smoke = false;
};

struct AetherMote {
    float x = 0, y = 0, vx = 0, vy = 0;
    float age = 0, lifetime = AETHER_MOTE_LIFETIME, phase = 0;
    int value = 1;
};

struct KillComboPopup {
    float x = 0, y = 0;       // world-space kill location (enemy centre)
    float age = 0, duration = 1.f;
    int combo = 1;
    int points = 0;
};

struct WeatherState {
    float rain = 0, snow = 0, gust = 0;
};

static const BackgroundTheme& backgroundThemeForStyle(int style) {
    static constexpr BackgroundTheme themes[] = {
        {{0.045f, 0.12f, 0.27f, 1}, {0.34f, 0.54f, 0.68f, 1}, {0.77f, 0.87f, 0.92f, 0.19f}, {0.90f, 0.94f, 1.f, 0.94f}, {0.31f, 0.70f, 0.74f, 0.94f}, {0.98f, 0.77f, 0.38f, 1}, {0.90f, 0.95f, 1.f, 0.52f}, {0.22f, 0.38f, 0.49f, 0.58f}, {0.07f, 0.16f, 0.25f, 0.86f}},
        {{0.25f, 0.12f, 0.16f, 1}, {0.82f, 0.54f, 0.31f, 1}, {0.92f, 0.72f, 0.50f, 0.18f}, {1.f, 0.87f, 0.65f, 0.94f}, {0.64f, 0.38f, 0.24f, 0.94f}, {0.96f, 0.65f, 0.30f, 1}, {1.f, 0.87f, 0.69f, 0.45f}, {0.52f, 0.35f, 0.29f, 0.62f}, {0.26f, 0.16f, 0.13f, 0.88f}},
        {{0.035f, 0.19f, 0.22f, 1}, {0.37f, 0.72f, 0.57f, 1}, {0.70f, 0.91f, 0.78f, 0.2f}, {1.f, 0.94f, 0.66f, 0.92f}, {0.32f, 0.67f, 0.47f, 0.94f}, {0.75f, 0.94f, 0.43f, 1}, {0.89f, 1.f, 0.87f, 0.48f}, {0.19f, 0.42f, 0.36f, 0.58f}, {0.055f, 0.19f, 0.15f, 0.86f}},
        {{0.055f, 0.035f, 0.13f, 1}, {0.24f, 0.10f, 0.25f, 1}, {0.55f, 0.43f, 0.61f, 0.15f}, {0.93f, 0.84f, 0.90f, 0.94f}, {0.48f, 0.24f, 0.48f, 0.94f}, {0.80f, 0.23f, 0.42f, 1}, {0.91f, 0.79f, 1.f, 0.5f}, {0.20f, 0.13f, 0.27f, 0.62f}, {0.065f, 0.04f, 0.12f, 0.9f}},
        {{0.012f, 0.055f, 0.12f, 1}, {0.035f, 0.20f, 0.31f, 1}, {0.31f, 0.62f, 0.72f, 0.12f}, {0.73f, 0.89f, 1.f, 0.92f}, {0.15f, 0.48f, 0.68f, 0.94f}, {0.1f, 0.92f, 1.f, 1}, {0.64f, 0.92f, 1.f, 0.58f}, {0.055f, 0.17f, 0.26f, 0.66f}, {0.012f, 0.06f, 0.13f, 0.92f}},
        {{0.11f, 0.055f, 0.23f, 1}, {0.34f, 0.24f, 0.58f, 1}, {0.72f, 0.60f, 0.89f, 0.16f}, {0.94f, 0.84f, 1.f, 0.94f}, {0.56f, 0.38f, 0.79f, 0.94f}, {0.47f, 0.94f, 0.96f, 1}, {0.92f, 0.88f, 1.f, 0.58f}, {0.28f, 0.19f, 0.43f, 0.62f}, {0.10f, 0.065f, 0.20f, 0.9f}}
    };
    const int index = std::clamp(style, 0, WORLD_ART_STYLE_COUNT - 1);
    return themes[index];
}

class Game::Impl {
public:
    GLFWwindow* win = nullptr;
    void init(GLFWwindow* w);

    void input();

    void initDisplaySettings();

    bool applyDisplayResolution();

    void setFullscreen(bool enabled);

    int settingsRowAtCursor() const;

    int controlsRowAtCursor() const;

    void adjustSettingsSelection(int direction);

    void activateSettingsSelection();

    void handleSettingsMenuInput(bool up, bool down, bool left, bool right,
                                 bool enter, bool click);

    void updateScreenEffects(float dt);

    void triggerImpact(float strength, float worldX, float worldY,
                       float hitStop = 0.f, float flash = 0.f);

    void awardPlayerKill(int basePoints, float worldX, float worldY);

    void triggerComboOverdrive();

    void updateAetherMotes(float dt);

    void applyEnemyContactPush(Actor& enemy, float dt);

    void addFlow(float amount);

    void updateFlow(float dt);

    bool adrenalineActive() const;

    float scoreMultiplier() const;

    static float smooth01(float value);

    WeatherState currentWeather() const;

    static float hash01(float value);

    bool grassIsCut(float x, float y) const;

    void spawnFoliageBurst(float x, float y);

    void cutGrassNearPlayer();

    void updateFoliageParticles(float dt);

    void spawnPlatformBurst(const Platform& platform, float worldX, float worldY,
                            float spread, int count, float strength, bool sparks);

    void updatePlatformParticles(float dt);

    void triggerDoubleJumpThrust();
    void updateDoubleJumpThrust(float dt);
    void drawDoubleJumpThrust(Renderer& R) const;

    void step(float dt);

    Color clearColor() const;
    int frameLimit() const;

    void updateTitle();

    // ------------------------------------------------------------------ drawing
    void draw(Renderer& R);

private:
    static constexpr std::array<int, 6> FRAME_LIMIT_CHOICES{{30, 60, 120, 240, 480, 500}};
    static constexpr std::size_t KEY_ACTION_COUNT =
        static_cast<std::size_t>(KeyAction::COUNT);
    static constexpr std::array<int, KEY_ACTION_COUNT> DEFAULT_KEY_BINDINGS{{
        GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_SPACE, GLFW_KEY_S, GLFW_KEY_R,
        GLFW_KEY_C, GLFW_KEY_F, GLFW_KEY_X, GLFW_KEY_G, GLFW_KEY_B,
        GLFW_KEY_H, GLFW_KEY_V, GLFW_KEY_Y, GLFW_KEY_T, GLFW_KEY_Z
    }};
    static constexpr std::array<std::string_view, KEY_ACTION_COUNT> KEY_ACTION_LABELS{{
        "MOVE LEFT", "MOVE RIGHT", "JUMP", "DROP THROUGH", "SABER",
        "SPACE CAR", "FIRE SHOT", "FLAMETHROWER", "NET GRAPPLE",
        "CATAPULT", "ROPE PULL", "TEMPORARY BRIDGE", "ROCKET",
        "PLATFORM TYPE", "SLOW TIME"
    }};
    static constexpr int SETTINGS_ROW_COUNT = 11;
    static constexpr float SETTINGS_PANEL_X = W * 0.5f - 350.f;
    static constexpr float SETTINGS_PANEL_Y = 18.f;
    static constexpr float SETTINGS_PANEL_WIDTH = 700.f;
    static constexpr float SETTINGS_PANEL_HEIGHT = 738.f;
    static constexpr float SETTINGS_ROWS_Y = 132.f;
    static constexpr float SETTINGS_ROW_HEIGHT = 48.f;
    static constexpr float SETTINGS_ROW_GAP = 5.f;

    Audio audio;
#ifdef __ANDROID__
    int fpsFrameCount = 0, displayedFps = 0;
    std::chrono::steady_clock::time_point fpsSampleStart = std::chrono::steady_clock::now();
#endif
    std::vector<ScreenResolution> displayResolutions;
    std::size_t displayResolutionIndex = 0;
    std::array<int, KEY_ACTION_COUNT> keyBindings = DEFAULT_KEY_BINDINGS;
    std::array<bool, GLFW_KEY_LAST + 1> rawKeyHeld{}, rawKeyPressed{};
    int worldArtStyle = static_cast<int>(WorldArtStyle::FantasyAdventure);
    int settingsFrameLimit = 60;
    int settingsSelection = 0;
    int controlsSelection = 0;
    int windowedX = 0, windowedY = 0, windowedWidth = 0, windowedHeight = 0;
    bool settingsMenuOpen = false, fullscreen = false;
    bool controlsMenuOpen = false, waitingForBinding = false;
    bool bindingRejected = false, languageTurkish = false;
    bool settingsUpHeld = false, settingsDownHeld = false;
    bool settingsLeftHeld = false, settingsRightHeld = false;
    bool left = false, right = false, jumpHeld = false, downHeld = false, rHeld = false, enterHeld = false, carHeld = false, fireHeld = false, flamethrowerHeld = false, netHeld = false, catapultHeld = false, platformPullHeld = false, bridgeHeld = false, rocketHeld = false, transformHeld = false, slowTimeHeld = false, selectionClickHeld = false, escapeHeld = false, volumeDownHeld = false, volumeUpHeld = false;
    bool jumpEdge = false, downEdge = false, rEdge = false, enterEdge = false, carEdge = false, fireEdge = false, flamethrowerEdge = false, netEdge = false, catapultEdge = false, platformPullEdge = false, bridgeEdge = false, rocketEdge = false, transformEdge = false, slowTimeEdge = false, selectionClickEdge = false, escapeEdge = false, volumeDownEdge = false, volumeUpEdge = false;
    void clearEdges();

    std::mt19937 rng{std::random_device{}()};
    float rf(float a, float b);

    std::vector<Platform> plats;  // [0]=start island, [1]=destination, then PER per column
    std::vector<Jumper> jumpers;
    std::vector<PatrolEnemy> patrolEnemies;
    PursuitZone pursuitZone;
    std::vector<Cloud> clouds;
    std::vector<BackgroundStar> backgroundStars;
    std::vector<CelestialBody> celestialBodies;
    std::vector<Hazard> hazards;
    std::vector<Fireball> flameShots;
    std::vector<Fireball> playerFireShots;
    std::vector<EnemyProjectile> enemyProjectiles;
    std::vector<BloodParticle> bloodParticles;
    std::vector<FallingObject> fallingObjects;
    std::vector<BlastEffect> blastEffects;
    std::vector<ImpactShockwave> impactShockwaves;
    std::vector<PlatformParticle> platformParticles;
    std::vector<GrassCut> grassCuts;
    std::vector<FoliageParticle> foliageParticles;
    std::vector<BoostParticle> doubleJumpParticles;
    std::vector<AetherMote> aetherMotes;
    Actor pl;
    float worldW = 6000.f, camX = 0, camY = 0;
    float backdropWidth = W, backdropHeight = H;
    float shakeX = 0.f, shakeY = 0.f, shakeVelocityX = 0.f, shakeVelocityY = 0.f;
    float zoomPunch = 0.f, zoomVelocity = 0.f, cameraRoll = 0.f, cameraRollVelocity = 0.f;
    float hitStopTimer = 0.f, lightningTimer = 0.f, lightningStrength = 0.f;
    float coyote = 0, jbuf = 0, invuln = 0, arrivedTimer = 0;
    float health = MAX_PLAYER_HEALTH, damageSoundTimer = 0;
    float landingSquashTimer = 0, jumpStretchTimer = 0, playerHurtTimer = 0;
    bool enemyShoveLatched = false;
    bool enemyShoveContact = false;
    float flow = 0.f, flowSurgeTimer = 0.f, flowPulse = 0.f;
    float overdriveTimer = 0.f, overdriveNotifyTimer = 0.f, overdrivePulse = 0.f;
    int overdrivesTriggered = 0;
    float doubleJumpThrustTimer = 0.f;
    float airRollTimer = 0.f;
    float tornadoSpin = 0.f;
    float respawnEffectTimer = 0, checkpointPulseTimer = 0, checkpointNotifyTimer = 0;
    float chestNotifyTimer = 0;
    ChestRewardType chestNotifyReward = ChestRewardType::COINS;
    int chestNotifyAmount = 0;
    float checkpointCueX = 0, checkpointCueY = 0, levelDamageTaken = 0;
    float resultTime = 0, resultDamage = 0;
    float fallingSpawnTimer = 2.2f;
    float shieldTimer = 0, speedTimer = 0, jumpTimer = 0, parachuteTimer = 0, slowTimer = 0;
    float freezeTimer = 0, poisonTimer = 0, poisonTickTimer = 0;
    float carRideTime = 0, carStartX = 0, carStartY = 0, carTargetX = 0, carTargetY = 0;
    float rocketRideTime = 0, rocketStartX = 0, rocketStartY = 0, rocketTargetX = 0, rocketTargetY = 0;
    float ghostLifeTimer = 0, ghostX = 0, ghostY = 0;
    float fireX = 0, fireY = 0, fireTimer = 0, flamethrowerTimer = 0, flameShotCooldown = 0;
    float fireCooldown = 0.f;
    float saberSlashTimer = 0, saberSlashCooldown = 0;
    float footstepTimer = 0;
    float netStartX = 0, netStartY = 0, netRideTime = 0, netRideDuration = 0;
    float netCastTimer = 0, netSlowTimer = 0, netCastStartX = 0, netCastStartY = 0;
    float catapultStartX = 0, catapultStartY = 0, catapultRideTime = 0, catapultRideDuration = 0;
    float platformPullStartX = 0, platformPullStartY = 0, platformPullEndX = 0, platformPullEndY = 0, platformPullTime = 0, platformPullDuration = 0;
    int airJumps = 0, maxAirJumps = 0, faceDir = 1, nSeg = 0;
    int fireDir = 1, flamethrowerDir = 1, netTargetPlatform = -1, catapultTargetPlatform = -1, platformPullTarget = -1;
    int checkpointPlatform = -1, carPlatformIndex = -1, rocketPlatformIndex = -1, prisonPlatformIndex = -1;
    float selectionCursorX = -1.f, selectionCursorY = -1.f;
    int numberKeysHeld = 0, levelCheatEdge = 0;
    float prologueTime = 0, openingMessageTimer = 0, exitMessageTimer = 0;
    float missionBriefingTime = 0.f;
    float rivalAirHabit = 0.25f, rivalMessageTimer = 0, rivalSpawnTryTimer = 0;
    int rivalEncounters = 0;
    const char* rivalMessage = "";
    const char* rivalMessageSpeaker = "THE PURSUER";
    int prologuePage = 0;
    bool showPrologue = SHOW_PREQUEL;
    bool missionBriefingActive = true;
    bool missionJournalOpen = false;
    bool mythicEndingChoiceOpen = false;
    bool mythicEndingResolved = false;
    unsigned char mythicEndingChoice = 0;
    unsigned char mythicEndingMemory = 9;
    MythicMemoryBond::Bond mythicBond{};
    MythicMemoryBond::Event mythicBondLastEvent = MythicMemoryBond::Event::ShadeFreed;
    bool mythicUsedSpringThisLevel = false;
    bool mythicRecoveredChestThisLevel = false;
    bool mythicUsedPortalThisLevel = false;
    bool mythicTouchedLandmarkThisLevel = false;
    bool mythicCrossedMovingPlatformThisLevel = false;
    bool mythicChangedElevationThisLevel = false;
    bool mythicAlternateEndingUnlocked = false;
    bool journalHeld = false, journalEdge = false;
    bool rivalDefeatedThisLevel = false;
    MythicScene::CooldownState mythicSceneCooldowns{};
    MythicScene::VisualCue activeMythicVisual = MythicScene::VisualCue::None;
    float activeMythicVisualTimer = 0.f;
    bool jumping = false, over = false, arrived = false, carRiding = false, platformSelectMode = false;
    bool rocketRiding = false;
    bool prisonGuardAlive = false, prisonerFreed = false;
    bool rivalSpawnedThisLevel = false;
    bool fireActive = false, flamethrowerActive = false;
    bool netActive = false, netEnemyHeld = false;
    bool catapultActive = false, platformPullActive = false;
    int carCharges = FEATURE_CHARGES_PER_LEVEL;
    int rocketCharges = FEATURE_CHARGES_PER_LEVEL;
    PlayerRoster::Id selectedCharacter = PlayerRoster::Id::Wayfarer;
    int flamethrowerCharges = FEATURE_CHARGES_PER_LEVEL;
    int netCharges = FEATURE_CHARGES_PER_LEVEL;
    int catapultCharges = FEATURE_CHARGES_PER_LEVEL;
    int platformPullCharges = FEATURE_CHARGES_PER_LEVEL;
    int bridgeCharges = FEATURE_CHARGES_PER_LEVEL;
    int platformTypeCharges = FEATURE_CHARGES_PER_LEVEL;
    int slowTimeCharges = FEATURE_CHARGES_PER_LEVEL;
    bool shadersEnabled = true;
    bool exitBlocked = false;
    float time = 0, worldTime = 0, slowTimeTimer = 0, levelElapsedTime = 0;
    float titleTimer = 0, scroll = 0, levelFlash = 0;
    int level = 1, lives = 3, score = 0, bonus = 0, totalCoins = 0;
    int levelKills = 0, levelScoreStart = 0;
    int killCombo = 0;
    float killComboTimer = 0.f, killComboPulse = 0.f;
    std::vector<KillComboPopup> killComboPopups;
    int totalGems = 0, levelCoinsStart = 0, levelGemsStart = 0;
    int mythicRelicsRecovered = 0;
    int levelLivesStart = 3;
    bool realmRelicFound = false;
    std::array<bool, 10> mythicRelicsByRealm{};
    std::array<bool, 10> mythicShadesFreed{};
    std::array<bool, 10> mythicWraithsDefeated{};
    std::array<bool, 10> mythicVowsCompleted{};
    std::array<bool, 10> mythicVowMemories{};
    std::array<unsigned char, 10> mythicContractStages{};
    std::array<bool, 10> mythicContractsCompleted{};
    int resultPoints = 0, resultCoins = 0, resultGems = 0, resultKills = 0, resultMedal = 0;
    std::vector<int> bestLevelScores;
    std::vector<float> bestLevelTimes;
    bool resultNewBest = false;
    bool resultNewBestScore = false;
    bool resultNewBestTime = false;

    static constexpr float VOLUME_SLIDER_X = 1030.f;
    static constexpr float VOLUME_SLIDER_W = 150.f;
    static constexpr float SHADER_BUTTON_X = 1185.f;
    static constexpr float SHADER_BUTTON_Y = 76.f;
    static constexpr float SHADER_BUTTON_W = 112.f;
    static constexpr float SHADER_BUTTON_H = 28.f;
    float SY(float wy) const;
    float riseSpeed() const;
    float incomingDamageScale() const;
    float maxPlayerHealth() const;

    static const char* featureText(int lv);

    int boundKey(KeyAction action) const;

        bool validRebindKey(int key) const;

        bool keyAlreadyBound(int key, std::size_t except) const;

        std::string keyName(int key) const;

        std::string_view translate(std::string_view english) const;

        void loadUserOptions();

        void saveUserOptions() const;

        void updateControlsMenuInput();

    void newGame(int startingLevel = 1);

    int jumperTarget() const;

    int requiredKillCount() const;
    int requiredPointCount() const;
    int currentLevelPoints() const;
    bool levelObjectivesMet() const;

    void captureLevelResults();

    // ------------------------------------------------------------------ level setup
    void loadLevel(int lv);

    void spawnPlatform(Platform& p, float y, int sg, int row);

    void maybeAssignPlatformAction(Platform& p);

    void ensureIntroPlatformActions();
    void ensureTeleportPair();

    void applyHandcraftedSetPiece();

    void spawnPatrolEnemies();

    void updatePowerupTimers(float dt);

    void updateGhost(float dt);

    void updateHazards(float dt);

    void updatePursuitZone(float dt);

    void spawnFallingObject();

    void spawnBlastParticles(float x, float y);

    void damageHealth(float amount);

    void explodeFallingBomb(const FallingObject& object, bool canDamagePlayer);

    void awardCoins(int count);

    void collectPowerup(PowerType power);

    void updateFallingObjects(float dt, bool collideWithPlayer);

    void updatePlatforms(float dt);

    void updatePlatformActions(float dt);

    float platformSweeperX(const Platform& p) const;

    float platformGeyserStrength(const Platform& p) const;

    float platformGeyserCharge(const Platform& p) const;

    float platformFanStrength(const Platform& p) const;

    float platformFanCharge(const Platform& p) const;

    float platformSpikeExtend(const Platform& p) const;

    float platformSpikeWarning(const Platform& p) const;

    float platformCrusherDrop(const Platform& p) const;

    float platformCrusherCharge(const Platform& p) const;

    void platformOrbiterPos(const Platform& p, float& x, float& y) const;

    void platformPendulumPos(const Platform& p, float& x, float& y,
                             float& angle) const;

    float platformPendulumStrength(const Platform& p) const;

    float platformPendulumCharge(const Platform& p) const;

    void platformVortexCore(const Platform& p, float& x, float& y) const;

    float platformVortexStrength(const Platform& p) const;

    float platformVortexCharge(const Platform& p) const;

    float platformTurretX(const Platform& p) const;

    // ------------------------------------------------------------------ physics
    float platformSurfaceY(const Platform& p, float x, bool previous = false) const;

    void physics(Actor& a, float dt, bool& bounced);

    static float approach(float v, float target, float d);

    void tryTeleport(Actor& a, int idx);

    void updatePlayer(float dt);

    bool selectablePlatform(int index) const;

    int hoveredPlatformIndex() const;

    bool randomizeSelectedPlatform();

    void drawPlatformSelectionOverlay(Renderer& R) const;

    void summonSpacecar();

    void updateSpacecar(float dt);

    void launchRocket();

    void updateRocket(float dt);

    bool startNetGrapple();

    bool catchEnemyWithNet();

    void throwCaughtEnemy();

    void updateNetEnemies(float dt);

    void updateNetGrapple(float dt);

    bool startPlatformPull();

    bool createTemporaryBridge();

    void updatePulledPlatform(float dt);

    bool startCatapult();

    void updateCatapult(float dt);

    void updateFireball(float dt);

    void updateEnemyProjectiles(float dt, bool canHitPlayer);

    void freePrisoner();

    void announceRivalDefeat();

    // ------------------------------------------------------------------ jumper AI
    void setJumperSpawnPoint(Jumper& j);

    void updateJumperRespawns(float dt);

    void respawnJumper(Jumper& j);

    void markJumperForRespawn(Jumper& j);

    bool jumperCanUsePlatform(const Platform& p) const;

    bool jumperOnScreen(const Actor& a) const;

    bool playerNearJumper(const Actor& a) const;

    bool updateJumperRecovery(Jumper& j, float dt);

    void updateRivalEncounter(float dt);

    void updateRival(Jumper& j, float dt);

    bool groundAhead(float x, float y) const;
    bool platformReachableUp(const Actor& a, int dir) const;

    void jumperPhysics(Jumper& j, float dt, bool& bounced);

    bool jumperHasDied(const Actor& a) const;

    bool blinkJumper(Jumper& j, float dx, float blinkDistance, float cooldown);

    void shootJumperProjectile(Jumper& j, float dx, EnemyProjectileType type);

    void updateJumper(Jumper& j, float dt);

    void updateBeeJumper(Jumper& j, float dt);

    void updatePrisonGuard(Jumper& j, float dt);

    void updatePatrolEnemies(float dt);

    // ------------------------------------------------------------------ interactions
    void performSaberSlash();

    void collidePlayerJumpers(float dt);

    void collidePatrolEnemies(float dt);

    bool collidePlatformActions(float dt);

    void collideHazards(float dt);

    bool applyContactDamage(float damagePerSecond, float dt);

    bool applyContactDamageAmount(float amount);

    void applyPoisonDamage();

    void applyEnemyProjectileDamage(const EnemyProjectile& projectile);

    void respawnPlayer();

    void hitPlayer(bool ignoreInvulnerability = false);

    void spawnBloodBurst(int count);

    void updateBloodParticles(float dt);

    void drawBloodParticles(Renderer& R) const;

    void loseLife();

    void updateCoins();

    // ------------------------------------------------------------------ drawing bits
    void drawCelestialBackdrop(Renderer& R, const BackgroundTheme& theme,
                               float daylight) const;

    static Color mixColor(Color from, Color to, float amount);

    void drawCycleOrb(Renderer& R, float cx, float cy, float radius,
                      Color surface, Color glow) const;

    void drawImpactEffects(Renderer& R) const;

    void drawCheckpointCue(Renderer& R) const;

    void drawLiquidPool(Renderer& R, float cx, float surfaceY, float width,
                        bool lava) const;

    void drawFoliage(Renderer& R, const Platform& platform, float sx, float sy) const;

    void drawAmbientWildlife(Renderer& R, float daylight) const;

    void drawEnvironmentAtmosphere(Renderer& R, float daylight) const;

    void drawCelestialBody(Renderer& R, float cx, float cy, const CelestialBody& body,
                           Color surface, Color ringColor) const;

    void drawBackgroundClouds(Renderer& R, const BackgroundTheme& theme) const;

    void drawDistantMountains(Renderer& R, const BackgroundTheme& theme) const;

    void drawPowerup(Renderer& R, const Platform& p) const;

    void drawTreasureChest(Renderer& R, const Platform& p) const;

    void drawFallingObjects(Renderer& R) const;

    void drawPlatformAction(Renderer& R, const Platform& p) const;

    void drawAetherMotes(Renderer& R) const;

    void drawPlatformBuilding(Renderer& R, const Platform& p, float sx, float sy,
                              float alpha) const;

    void drawPlatformUnderstructure(Renderer& R, const Platform& p, float sx, float sy,
                                    float bodyHeight, Color body, Color accent,
                                    float alpha) const;

    void drawPlatformBiomeDressing(Renderer& R, const Platform& p, float sx, float sy,
                                   float bodyHeight, Color top, Color body, Color accent,
                                   float alpha, float seed) const;

    void drawPlatformParticles(Renderer& R) const;

    void drawPlatform(Renderer& R, const Platform& p);

    void drawHazard(Renderer& R, const Hazard& h) const;

    void drawPursuitZone(Renderer& R) const;

    void drawPursuitZoneNotification(Renderer& R) const;

    void drawFireball(Renderer& R) const;

    void drawFireball(Renderer& R, const Fireball& fireball) const;

    void drawEnemyProjectile(Renderer& R, const EnemyProjectile& projectile) const;

    void drawFlamethrower(Renderer& R, const Fireball& flame) const;

    void drawCatapult(Renderer& R) const;

    void drawNetGrapple(Renderer& R) const;

    void drawPlatformPullRope(Renderer& R) const;

    void drawSpacecar(Renderer& R) const;

    void drawRocket(Renderer& R) const;

    void drawRivalTarget(Renderer& R, const Jumper& j) const;

    void drawRivalMessage(Renderer& R) const;

    void drawPatrolEnemy(Renderer& R, const PatrolEnemy& enemy) const;

    void drawJumper(Renderer& R, const Jumper& j);

    void drawPrisoner(Renderer& R) const;

    void drawGhost(Renderer& R) const;

    void drawPlayer(Renderer& R);

    void drawKeyBadge(Renderer& R, float centerX, KeyAction action) const;

    void drawPrologueText(Renderer& R, std::string_view text, float x, float y,
                          float scale, float maxWidth, float lineHeight, Color color) const;

    void drawPrologueCharacter(Renderer& R) const;

    void drawPrologue(Renderer& R) const;

    void drawOpeningMessage(Renderer& R) const;

    void drawGodMissionBriefing(Renderer& R) const;

    void drawMythicJournal(Renderer& R) const;
    void drawMythicEnding(Renderer& R) const;
    void dispatchMythicScene(MythicScene::EventKind event, bool firstVisit = false);
    void recordMythicContractBeat(unsigned char stage);
    void recordMythicBondEvent(MythicMemoryBond::Event event);
    void evaluateMythicVow();
    void drawMythicSceneCue(Renderer& R) const;

    void drawExitLockedMessage(Renderer& R) const;

    void drawSettingsMenu(Renderer& R) const;

    void drawControlsMenu(Renderer& R) const;

#ifdef __ANDROID__
    void drawMobileFps(Renderer& R);

    void drawMobileButton(Renderer& R, float x, float y, float w, float h,
                          std::string_view title, std::string_view binding, int key,
                          Color accent, bool disabled = false, float phase = 0.f,
                          int charges = -1) const;

    void drawMobileControls(Renderer& R) const;
#endif

    void drawHUD(Renderer& R);

    void drawCheckpointNotification(Renderer& R) const;

    void drawChestNotification(Renderer& R) const;

    void drawKillCombo(Renderer& R) const;

    void drawComboOverdrive(Renderer& R) const;

    void drawResultsOverlay(Renderer& R) const;
};
