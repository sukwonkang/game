#include "game_impl.h"

void Game::Impl::updateJumperRespawns(float dt) {
    for (Jumper& j : jumpers) {
        if (!j.dead || j.guardian) continue;
        j.respawnTimer -= dt;
        if (j.respawnTimer <= 0.f) respawnJumper(j);
    }
}

void Game::Impl::respawnJumper(Jumper& j) {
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
    j.delay = 0.f;
    j.stun = j.abilityTimer = 0.f;
    j.abilityCooldown = rf(0.7f, 1.4f);
    j.shotCooldown = rf(0.8f, 1.5f);
    j.rivalMode = RivalMode::HUNT;
    j.rivalTimer = 0.f;
    j.rivalCooldown = 1.2f;
    j.rivalIntercept = false;
    j.playerKilled = false;
    j.dead = false;
    j.respawnTimer = 0.f;
}

void Game::Impl::markJumperForRespawn(Jumper& j) {
    if (j.dead) return;
    j.dead = true;
    j.playerKilled = false;
    j.respawnTimer = j.rival ? 2.8f : rf(2.2f, 3.8f);
}

bool Game::Impl::jumperCanUsePlatform(const Platform& p) const {
    return p.solid && p.y > 40.f && p.y < WH - 320.f &&
        (p.t == P_NORMAL || p.t == P_SPRING || p.t == P_ICE ||
         p.t == P_CONVEYOR || p.t == P_MOVING || p.t == P_CHECKPOINT);
}

bool Game::Impl::jumperOnScreen(const Actor& a) const {
    const float sx = a.x - camX - a.w * 0.5f;
    const float sy = SY(a.y + a.h);
    return sx + a.w > 0.f && sx < W && sy + a.h > 0.f && sy < H;
}

bool Game::Impl::playerNearJumper(const Actor& a) const {
    const float dx = pl.x - a.x;
    const float dy = (pl.y + pl.h * 0.5f) - (a.y + a.h * 0.5f);
    return dx * dx + dy * dy <= JUMPER_FOLLOW_DISTANCE * JUMPER_FOLLOW_DISTANCE;
}

bool Game::Impl::updateJumperRecovery(Jumper& j, float dt) {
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

void Game::Impl::updateRivalEncounter(float dt) {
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
    rival.delay = 0.f;
    rival.rivalCooldown = 1.2f;
    jumpers.push_back(rival);

    rivalSpawnedThisLevel = true;
    rivalEncounters++;
    rivalMessage = rivalEncounters == 1 ? "THE PURSUER HAS FOUND YOU" : "THE PURSUER RETURNS";
    rivalMessageTimer = 3.f;
}

void Game::Impl::updateRival(Jumper& j, float dt) {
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
            const float predictedX = pl.x + pl.vx * 0.18f;
            const int dir = predictedX > a.x + 8.f ? 1 : predictedX < a.x - 8.f ? -1 : 0;
            const float speed = std::min(520.f, 235.f + level * 6.f +
                                                  std::clamp((distance - 260.f) * 0.24f, 0.f, 280.f));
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

bool Game::Impl::groundAhead(float x, float y) const {
    for (auto& p : plats)
        if (p.solid && x >= p.x && x <= p.x + p.w && p.y <= y + 6.f && p.y >= y - 80.f) return true;
    return false;
}

bool Game::Impl::platformReachableUp(const Actor& a, int dir) const {
    float x0 = a.x, x1 = a.x + dir * 210.f;
    float lo = std::min(x0, x1) - 20.f, hi = std::max(x0, x1) + 20.f;
    for (auto& p : plats)
        if (p.solid && p.y > a.y + 18.f && p.y < a.y + 135.f && p.x < hi && p.x + p.w > lo) return true;
    return false;
}

void Game::Impl::jumperPhysics(Jumper& j, float dt, bool& bounced) {
    if ((j.species == JumperSpecies::GLIDER || j.species == JumperSpecies::WRAITH) &&
        !j.a.grounded && j.a.vy < 0.f)
        j.a.vy += G * 0.65f * dt;
    physics(j.a, dt, bounced);
}

bool Game::Impl::jumperHasDied(const Actor& a) const {
    if (a.y + a.h > CEIL_Y || a.y < LAVA_Y) return true;
    return a.grounded && a.ground >= 0 && a.ground < static_cast<int>(plats.size()) &&
        plats[a.ground].t == P_SPIKE;
}

bool Game::Impl::blinkJumper(Jumper& j, float dx, float blinkDistance, float cooldown) {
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

void Game::Impl::shootJumperProjectile(Jumper& j, float dx, EnemyProjectileType type) {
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

void Game::Impl::updateJumper(Jumper& j, float dt) {
    if (j.dead || j.netCaptured || j.netThrown) return;
    if (j.guardian) {
        updatePrisonGuard(j, dt);
        return;
    }
    if (j.rival) {
        updateRival(j, dt);
        return;
    }
    if (j.species == JumperSpecies::BEE) {
        updateBeeJumper(j, dt);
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
        const float distance = std::hypot(dx, pl.y - a.y);
        float speed = std::min(520.f, 205.f + level * 13.f +
                                        std::clamp((distance - 240.f) * 0.24f, 0.f, 300.f));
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

void Game::Impl::updateBeeJumper(Jumper& j, float dt) {
    Actor& bee = j.a;
    j.abilityCooldown = std::max(0.f, j.abilityCooldown - dt);
    j.abilityTimer = std::max(0.f, j.abilityTimer - dt);
    j.stun = std::max(0.f, j.stun - dt);
    bee.grounded = false;
    bee.ground = -1;
    bee.drop = 0.f;

    float homeX = j.spawnX;
    float homeY = j.spawnY + 92.f;
    if (j.spawnPlatform >= 0 && j.spawnPlatform < static_cast<int>(plats.size())) {
        const Platform& home = plats[j.spawnPlatform];
        if (jumperCanUsePlatform(home)) {
            homeX = std::clamp(j.spawnX, home.x + bee.w * 0.5f,
                               home.x + home.w - bee.w * 0.5f);
            homeY = home.y + 92.f;
        }
    }

    float targetX = homeX + std::sin(worldTime * 1.7f + j.seed) * 28.f;
    float targetY = homeY + std::sin(worldTime * 3.2f + j.seed) * 12.f;
    const float dx = pl.x - bee.x;
    const float dy = pl.y + pl.h * 0.55f - bee.y;
    const float distance = std::hypot(dx, dy);
    const bool active = j.delay <= 0.f && j.stun <= 0.f;

    if (active) {
        const float orbit = worldTime * 1.4f + j.seed;
        targetX = pl.x + std::cos(orbit) * 76.f;
        targetY = pl.y + pl.h * 0.55f + std::sin(orbit) * 48.f;
        if (distance < 235.f && j.abilityCooldown <= 0.f) {
            j.abilityTimer = 0.32f;
            j.abilityCooldown = 2.1f;
        }
    }

    if (j.delay > 0.f) j.delay = std::max(0.f, j.delay - dt);
    const float minY = LAVA_Y + 45.f;
    const float maxY = CEIL_Y - bee.h - 105.f;
    targetX = std::clamp(targetX, bee.w * 0.5f, worldW - bee.w * 0.5f);
    targetY = std::clamp(targetY, minY, maxY);

    if (j.abilityTimer > 0.f && active) {
        const float aimX = pl.x + pl.vx * 0.12f - bee.x;
        const float aimY = pl.y + pl.h * 0.5f - bee.y;
        const float aimLength = std::max(1.f, std::hypot(aimX, aimY));
        bee.vx = aimX / aimLength * 390.f;
        bee.vy = aimY / aimLength * 390.f;
    } else {
        const float steering = j.stun > 0.f ? 620.f : 980.f;
        bee.vx = approach(bee.vx, std::clamp((targetX - bee.x) * 2.2f, -220.f, 220.f),
                          steering * dt);
        bee.vy = approach(bee.vy, std::clamp((targetY - bee.y) * 2.2f, -200.f, 200.f),
                          steering * dt);
    }

    bee.x = std::clamp(bee.x + bee.vx * dt, bee.w * 0.5f, worldW - bee.w * 0.5f);
    bee.y = std::clamp(bee.y + bee.vy * dt, minY, maxY);
}

void Game::Impl::updatePrisonGuard(Jumper& j, float dt) {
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

void Game::Impl::updatePatrolEnemies(float dt) {
    for (PatrolEnemy& enemy : patrolEnemies) {
        if (enemy.dead || enemy.netCaptured || enemy.netThrown) continue;
        enemy.turnFlash = std::max(0.f, enemy.turnFlash - dt);
        if (enemy.platform < 0 || enemy.platform >= static_cast<int>(plats.size())) {
            enemy.dead = true;
            continue;
        }
        const Platform& platform = plats[enemy.platform];
        if (!platform.solid || platform.t != P_NORMAL) {
            enemy.dead = true;
            continue;
        }
        enemy.minX = platform.x + enemy.a.w * 0.72f;
        enemy.maxX = platform.x + platform.w - enemy.a.w * 0.72f;
        if (enemy.maxX <= enemy.minX) {
            enemy.dead = true;
            continue;
        }
        enemy.a.x += enemy.direction * enemy.speed * dt;
        if (enemy.a.x <= enemy.minX) {
            enemy.a.x = enemy.minX;
            enemy.direction = 1;
            enemy.turnFlash = 0.18f;
        } else if (enemy.a.x >= enemy.maxX) {
            enemy.a.x = enemy.maxX;
            enemy.direction = -1;
            enemy.turnFlash = 0.18f;
        }
        enemy.a.y = platform.y;
        enemy.a.vx = enemy.direction * enemy.speed;
        enemy.a.vy = 0.f;
        enemy.a.grounded = true;
        enemy.a.ground = enemy.platform;
    }
}

void Game::Impl::performSaberSlash(bool automatic) {
    int targetIndex = -1;
    float targetCost = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(jumpers.size()); i++) {
        const Jumper& j = jumpers[i];
        if (j.dead || j.netCaptured || j.netThrown || j.delay > 0.f ||
            (j.guardian && !prisonGuardAlive)) continue;
        const float dx = j.a.x - pl.x;
        const float forwardDistance = dx * faceDir;
        const float verticalDistance =
            std::fabs((j.a.y + j.a.h * 0.5f) - (pl.y + pl.h * 0.5f));
        if (automatic) {
            if (std::fabs(dx) > 142.f || verticalDistance > 82.f) continue;
        } else if (forwardDistance < -10.f || forwardDistance > 112.f || verticalDistance > 58.f) {
            continue;
        }
        const float cost = (automatic ? std::fabs(dx) : forwardDistance) + verticalDistance * 0.7f;
        if (cost < targetCost) {
            targetCost = cost;
            targetIndex = i;
        }
    }
    int patrolTarget = -1;
    for (int i = 0; i < static_cast<int>(patrolEnemies.size()); ++i) {
        const PatrolEnemy& enemy = patrolEnemies[i];
        if (enemy.dead || enemy.netCaptured || enemy.netThrown) continue;
        const float dx = enemy.a.x - pl.x;
        const float forwardDistance = dx * faceDir;
        const float verticalDistance =
            std::fabs((enemy.a.y + enemy.a.h * 0.5f) - (pl.y + pl.h * 0.5f));
        if (automatic) {
            if (std::fabs(dx) > 142.f || verticalDistance > 82.f) continue;
        } else if (forwardDistance < -10.f || forwardDistance > 112.f || verticalDistance > 58.f) {
            continue;
        }
        const float cost = (automatic ? std::fabs(dx) : forwardDistance) + verticalDistance * 0.7f;
        if (cost < targetCost) {
            targetCost = cost;
            patrolTarget = i;
            targetIndex = -1;
        }
    }
    if (automatic && targetIndex < 0 && patrolTarget < 0) return;
    if (automatic) {
        const float targetX = targetIndex >= 0 ? jumpers[targetIndex].a.x
                                               : patrolEnemies[patrolTarget].a.x;
        faceDir = targetX >= pl.x ? 1 : -1;
    }
    saberSlashTimer = 0.24f;
    saberSlashCooldown = 0.38f;
    audio.play(SoundEffect::SaberSlash);
    cutGrassNearPlayer();

    if (targetIndex < 0 && patrolTarget >= 0) {
        PatrolEnemy& target = patrolEnemies[patrolTarget];
        target.dead = true;
        bonus += 80;
        triggerImpact(0.65f, target.a.x, target.a.y + target.a.h * 0.5f,
                      0.03f, 0.65f);
        return;
    }
    if (targetIndex < 0) return;

    Jumper& target = jumpers[targetIndex];
    if (target.guardian) {
        freePrisoner();
        triggerImpact(0.48f, target.a.x, target.a.y + target.a.h * 0.5f, 0.015f, 0.55f);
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
        target.respawnTimer = rf(2.2f, 3.8f);
        levelKills++;
        if (target.rival) announceRivalDefeat();
    }
    triggerImpact(target.armor > 0 ? 0.5f : 0.8f,
                  target.a.x, target.a.y + target.a.h * 0.5f,
                  target.armor > 0 ? 0.02f : 0.045f,
                  target.armor > 0 ? 0.5f : 0.9f);
    bonus += 100;
}

void Game::Impl::collidePlayerJumpers(float dt) {
    for (auto& j : jumpers) {
        if (j.dead || j.netCaptured || j.netThrown) continue;
        if (j.guardian && !prisonGuardAlive) continue;
        if (j.delay > 0 || j.stun > 0) continue;
        if (std::fabs(pl.x - j.a.x) > (pl.w + j.a.w) * 0.42f) continue;
        if (pl.y > j.a.y + j.a.h + 4.f || pl.y + pl.h < j.a.y) continue;
        if (pl.vy < 0 && pl.y > j.a.y + j.a.h * 0.45f) {  // stomp!
            const bool defeatsJumper = !j.guardian && j.armor == 0;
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
                j.respawnTimer = rf(2.2f, 3.8f);
                levelKills++;
                if (j.rival) announceRivalDefeat();
            }
            audio.play(SoundEffect::Stomp);
            triggerImpact(defeatsJumper ? 0.82f : 0.46f,
                          j.a.x, j.a.y + j.a.h * 0.5f,
                          defeatsJumper ? 0.045f : 0.018f,
                          defeatsJumper ? 0.9f : 0.45f);
            pl.vy = 640.f; pl.grounded = false; pl.ground = -1; jumping = false;
            airJumps = maxAirJumps;
            bonus += 100;
        } else if (applyContactDamage(JUMPER_DAMAGE_RATE, dt)) {
            return;
        }
    }
}

void Game::Impl::collidePatrolEnemies(float dt) {
    for (PatrolEnemy& enemy : patrolEnemies) {
        if (enemy.dead || enemy.netCaptured || enemy.netThrown) continue;
        const Actor& actor = enemy.a;
        if (std::fabs(pl.x - actor.x) > (pl.w + actor.w) * 0.42f ||
            pl.y > actor.y + actor.h + 4.f || pl.y + pl.h < actor.y)
            continue;
        if (pl.vy < 0.f && pl.y > actor.y + actor.h * 0.5f) {
            enemy.dead = true;
            pl.vy = 640.f;
            pl.grounded = false;
            pl.ground = -1;
            jumping = false;
            airJumps = maxAirJumps;
            bonus += 80;
            audio.play(SoundEffect::Stomp);
            triggerImpact(0.62f, actor.x, actor.y + actor.h * 0.5f,
                          0.028f, 0.62f);
        } else if (applyContactDamage(JUMPER_DAMAGE_RATE * 0.72f, dt)) {
            return;
        }
    }
}

void Game::Impl::collideHazards(float dt) {
    for (const Hazard& h : hazards) {
        if (std::fabs(pl.x - h.x) < pl.w * 0.5f + 18.f &&
            std::fabs(pl.y + pl.h * 0.5f - h.y) < pl.h * 0.5f + 12.f) {
            if (applyContactDamage(HAZARD_DAMAGE_RATE, dt)) return;
        }
    }
}

bool Game::Impl::applyContactDamage(float damagePerSecond, float dt) {
    if (dt <= 0.f || over || arrived || invuln > 0) return false;
    if (shieldTimer > 0) {
        hitPlayer();
        return true;
    }
    damageHealth(damagePerSecond * incomingDamageScale() * dt);
    if (damageSoundTimer <= 0.f) {
        audio.play(SoundEffect::Damage);
        damageSoundTimer = 0.55f;
        spawnBloodBurst(health <= 0.f ? 14 : 8);
        triggerImpact(0.35f, pl.x, pl.y + pl.h * 0.5f, 0.f, 0.35f);
    } else if (health <= 0.f) {
        spawnBloodBurst(14);
    }
    if (health > 0.f) return false;
    loseLife();
    return true;
}

void Game::Impl::applyPoisonDamage() {
    if (over || arrived || invuln > 0.f || shieldTimer > 0.f) return;
    damageHealth(3.f * incomingDamageScale());
    if (damageSoundTimer <= 0.f) {
        audio.play(SoundEffect::Damage);
        damageSoundTimer = 0.55f;
    }
    triggerImpact(0.22f, pl.x, pl.y + pl.h * 0.5f);
    spawnBloodBurst(health <= 0.f ? 12 : 4);
    if (health <= 0.f) loseLife();
}

void Game::Impl::applyEnemyProjectileDamage(const EnemyProjectile& projectile) {
    if (over || arrived || invuln > 0) return;
    if (shieldTimer > 0) {
        hitPlayer();
        return;
    }
    triggerImpact(0.58f, pl.x, pl.y + pl.h * 0.5f, 0.032f, 0.65f);
    const float damage = projectile.type == EnemyProjectileType::FROST ? 13.f :
                         projectile.type == EnemyProjectileType::TOXIC ? 10.f :
                         projectile.type == EnemyProjectileType::GUST ? 12.f : 16.f;
    damageHealth(damage * incomingDamageScale());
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

void Game::Impl::respawnPlayer() {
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
    respawnEffectTimer = 0.85f;
    landingSquashTimer = jumpStretchTimer = 0.f;
    slowTimer = freezeTimer = poisonTimer = poisonTickTimer = 0;
}

void Game::Impl::hitPlayer(bool ignoreInvulnerability) {
    if (!ignoreInvulnerability && invuln > 0) return;
    playerHurtTimer = 0.24f;
    triggerImpact(0.95f, pl.x, pl.y + pl.h * 0.5f, 0.05f, 1.f);
    audio.play(SoundEffect::Damage);
    if (shieldTimer > 0) {
        shieldTimer = 0;
        respawnPlayer();
        invuln = 1.5f;
        audio.play(SoundEffect::Respawn);
        return;
    }
    levelDamageTaken += health;
    health = 0.f;
    spawnBloodBurst(14);
    loseLife();
}

void Game::Impl::spawnBloodBurst(int count) {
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

void Game::Impl::updateBloodParticles(float dt) {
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

void Game::Impl::loseLife() {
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

void Game::Impl::updateCoins() {
    for (auto& p : plats) {
        if (!p.solid) continue;
        float cx = p.x + p.w * 0.5f, cy = p.y + 55.f;
        bool collected = std::fabs(pl.x - cx) < 26.f && std::fabs(pl.y + pl.h * 0.5f - cy) < 34.f;
        if (p.coin && collected) {
            p.coin = false;
            awardCoins(1);
            audio.play(SoundEffect::Coin);
        }
        const float gemY = p.y + 78.f;
        const bool collectedGem = std::fabs(pl.x - cx) < 26.f &&
                                  std::fabs(pl.y + pl.h * 0.5f - gemY) < 36.f;
        if (p.gem && collectedGem) {
            p.gem = false;
            bonus += 100;
            totalGems++;
            triggerImpact(0.25f, cx, gemY);
            audio.play(SoundEffect::Coin);
        }
        if (p.power != POWER_NONE && collected) {
            collectPowerup(p.power);
            p.power = POWER_NONE;
        }
        const float chestX = p.x + p.chestOffset;
        const float chestY = p.y + 11.f;
        const bool touchingChest =
            std::fabs(pl.x - chestX) < 34.f &&
            std::fabs(pl.y + pl.h * 0.5f - chestY) < 34.f;
        if (p.hasChest && !p.chestOpened && touchingChest) {
            p.chestOpened = true;
            p.chestOpenTimer = 0.55f;
            chestNotifyTimer = 2.8f;
            chestNotifyReward = p.chestReward;
            chestNotifyAmount = p.chestAmount;
            triggerImpact(0.42f, chestX, chestY);

            switch (p.chestReward) {
                case ChestRewardType::COINS:
                    awardCoins(p.chestAmount);
                    audio.play(SoundEffect::Coin);
                    break;
                case ChestRewardType::GEMS:
                    totalGems += p.chestAmount;
                    bonus += p.chestAmount * 100;
                    audio.play(SoundEffect::Coin);
                    break;
                case ChestRewardType::POWERUP:
                    collectPowerup(p.chestPower);
                    break;
                case ChestRewardType::EXTRA_LIFE:
                    if (lives < 6) {
                        lives++;
                    } else {
                        chestNotifyReward = ChestRewardType::COINS;
                        chestNotifyAmount = 10;
                        awardCoins(chestNotifyAmount);
                        audio.play(SoundEffect::Coin);
                    }
                    break;
            }
        }
    }
}

Color Game::Impl::mixColor(Color from, Color to, float amount) {
    return {from.r + (to.r - from.r) * amount,
            from.g + (to.g - from.g) * amount,
            from.b + (to.b - from.b) * amount,
            from.a + (to.a - from.a) * amount};
}
