#pragma once

#include <memory>

enum class SoundEffect {
    Jump,
    Footstep,
    Drop,
    Land,
    Spring,
    Stomp,
    Damage,
    LifeLost,
    Respawn,
    GameOver,
    Coin,
    Powerup,
    Checkpoint,
    Teleport,
    Rescue,
    Spacecar,
    Rocket,
    FireShot,
    Flamethrower,
    NetGrapple,
    Catapult,
    PlatformPull,
    Bridge,
    PlatformTypeChange,
    SelectionOpen,
    SelectionCancel,
    LevelComplete,
    SaberSlash,
    CharacterSelect,
    FireImpact,
    RuneShot,
    Geyser,
    EnemyShove,
    CrusherSlam,
    SpikeTrap,
    FanUpdraft,
    PendulumWhoosh,
    VortexPull,
    MotePickup,
    Overdrive,
    Count
};

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool init();
    void play(SoundEffect effect);
    void startMusic(int level);
    void updateMusic();
    void setVolume(float volume);
    float volume() const;
    void setEnabled(bool enabled);
    bool enabled() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
