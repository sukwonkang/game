#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "renderer.h"

// Each pilgrim keeps the same movement rules but changes one central
// combat/traversal strength, making selection a real run decision.
namespace PlayerRoster {

enum class Id : unsigned char { Wayfarer, Cinder, Zephyr, Bastion, Count };

struct Profile {
    std::string_view name;
    std::string_view epithet;
    std::string_view passive;
    Color armorTop;
    Color armorBottom;
    Color trim;
    float maxHealth;
    float damageScale;
    float speedScale;
    float fireCooldown;
    float fireSpeed;
    unsigned char bonusAirJumps;
    unsigned char firePellets;
};

inline constexpr std::array<Profile, static_cast<std::size_t>(Id::Count)> profiles{{
    {"WAYFARER", "The road remembers", "Balanced: one borrowed breath and steady fire.",
     {0.30f, 0.65f, 1.00f, 1.f}, {0.10f, 0.30f, 0.80f, 1.f},
     {1.00f, 0.78f, 0.20f, 1.f}, 100.f, 1.f, 1.f, 0.19f, 900.f, 0, 1},
    {"CINDER", "Ash answers the flame", "F fires three ember bolts in a widening fan.",
     {1.00f, 0.47f, 0.22f, 1.f}, {0.48f, 0.12f, 0.09f, 1.f},
     {1.00f, 0.84f, 0.32f, 1.f}, 95.f, 1.f, 1.f, 0.34f, 1040.f, 0, 3},
    {"ZEPHYR", "The sky leaves a path", "Faster stride and one extra midair jump.",
     {0.40f, 0.93f, 0.91f, 1.f}, {0.08f, 0.32f, 0.49f, 1.f},
     {0.66f, 1.00f, 0.88f, 1.f}, 90.f, 1.f, 1.12f, 0.16f, 920.f, 1, 1},
    {"BASTION", "The last stone stands", "More health and reduced incoming damage.",
     {0.84f, 0.72f, 0.45f, 1.f}, {0.28f, 0.22f, 0.17f, 1.f},
     {0.97f, 0.88f, 0.58f, 1.f}, 135.f, 0.78f, 0.94f, 0.23f, 860.f, 0, 1}
}};

inline constexpr const Profile& get(Id id) noexcept {
    const auto index = static_cast<std::size_t>(id);
    return profiles[index < profiles.size() ? index : 0];
}

inline constexpr Id cycle(Id id, int direction) noexcept {
    const int count = static_cast<int>(Id::Count);
    const int current = static_cast<int>(id);
    return static_cast<Id>((current + direction + count) % count);
}

} // namespace PlayerRoster
