#include "game_impl.h"

void Game::Impl::newGame(int startingLevel) {
    level = 1; lives = 3; bonus = 0; score = 0; totalCoins = 0; totalGems = 0; over = false;
    selectedCharacter = PlayerRoster::Id::Wayfarer;
    mythicRelicsRecovered = 0;
    mythicRelicsByRealm.fill(false);
    mythicShadesFreed.fill(false);
    mythicWraithsDefeated.fill(false);
    mythicContractStages.fill(0);
    mythicContractsCompleted.fill(false);
    mythicVowsCompleted.fill(false);
    mythicVowMemories.fill(false);
    mythicAlternateEndingUnlocked = false;
    mythicBond = MythicMemoryBond::Bond{};
    missionJournalOpen = false;
    mythicEndingChoiceOpen = false;
    mythicEndingResolved = false;
    mythicEndingChoice = 0;
    mythicEndingMemory = 9;
    resultNewBest = false;
    resultNewBestScore = false;
    resultNewBestTime = false;
    flow = flowSurgeTimer = flowPulse = 0.f;
    overdriveTimer = overdriveNotifyTimer = overdrivePulse = 0.f;
    overdrivesTriggered = 0;
    enemyShoveLatched = enemyShoveContact = false;
    impactShockwaves.clear();
    platformParticles.clear();
    grassCuts.clear();
    foliageParticles.clear();
    doubleJumpParticles.clear();
    aetherMotes.clear();
    doubleJumpThrustTimer = 0.f;
    airRollTimer = 0.f;
    tornadoSpin = 0.f;
    shakeX = shakeY = shakeVelocityX = shakeVelocityY = 0.f;
    zoomPunch = zoomVelocity = cameraRoll = cameraRollVelocity = 0.f;
    hitStopTimer = lightningTimer = lightningStrength = 0.f;
    rivalAirHabit = 0.25f; rivalEncounters = 0; rivalMessageTimer = 0;
    rivalSpawnTryTimer = 0; rivalSpawnedThisLevel = false; rivalMessage = "";
    rivalMessageSpeaker = "THE PURSUER";
    carRiding = false; carPlatformIndex = -1;
    rocketRiding = false; rocketPlatformIndex = -1;
    ghostLifeTimer = 0;
    fireActive = false; flameShots.clear(); playerFireShots.clear(); fireCooldown = 0.f;
    flamethrowerActive = false;
    netActive = false; netEnemyHeld = false; netTargetPlatform = -1;
    netCastTimer = netSlowTimer = 0.f;
    catapultActive = false; catapultTargetPlatform = -1;
    platformPullActive = false; platformPullTarget = -1;
    platformSelectMode = false;
    bloodParticles.clear();
    killCombo = 0;
    killComboTimer = killComboPulse = 0.f;
    killComboPopups.clear();
    loadLevel(std::clamp(startingLevel, 1, 10));
}

int Game::Impl::jumperTarget() const {
    return 50 + 4 * (std::max(1, level) - 1);
}

int Game::Impl::requiredKillCount() const { return ENABLE_AIS ? std::max(5, (jumperTarget() + 3) / 4) : 0; }

int Game::Impl::requiredPointCount() const { return 800 + 200 * (std::clamp(level, 1, 12) - 1); }

int Game::Impl::currentLevelPoints() const { return std::max(0, bonus - levelScoreStart); }

bool Game::Impl::levelObjectivesMet() const {
    return (!ENABLE_AIS || levelKills >= requiredKillCount()) &&
           currentLevelPoints() >= requiredPointCount();
}

void Game::Impl::captureLevelResults() {
    resultTime = levelElapsedTime;
    resultPoints = currentLevelPoints();
    resultCoins = totalCoins - levelCoinsStart;
    resultGems = totalGems - levelGemsStart;
    resultKills = levelKills;
    resultDamage = levelDamageTaken;
    resultMedal = 1;
    if (resultDamage <= 35.f || resultGems > 0) resultMedal = 2;
    if ((resultDamage <= 10.f && resultGems > 0) || resultGems >= 2)
        resultMedal = 3;

    const std::size_t record = static_cast<std::size_t>(std::max(0, level - 1));
    if (record >= bestLevelScores.size()) {
        bestLevelScores.resize(record + 1);
        bestLevelTimes.resize(record + 1);
    }
    resultNewBestScore = bestLevelScores[record] == 0 ||
                         resultPoints > bestLevelScores[record];
    resultNewBestTime = bestLevelTimes[record] <= 0.f ||
                        resultTime < bestLevelTimes[record];
    resultNewBest = resultNewBestScore || resultNewBestTime;
    bestLevelScores[record] = std::max(bestLevelScores[record], resultPoints);
    if (bestLevelTimes[record] <= 0.f || resultTime < bestLevelTimes[record])
        bestLevelTimes[record] = resultTime;
    saveUserOptions();
}

void Game::Impl::loadLevel(int lv) {
    level = lv;
    levelLivesStart = lives;
    missionBriefingActive = true;
    missionBriefingTime = 0.f;
    realmRelicFound = false;
    mythicUsedSpringThisLevel = false;
    mythicRecoveredChestThisLevel = false;
    mythicUsedPortalThisLevel = false;
    mythicTouchedLandmarkThisLevel = false;
    mythicCrossedMovingPlatformThisLevel = false;
    mythicChangedElevationThisLevel = false;
    rivalDefeatedThisLevel = false;
    pursuitZone = PursuitZone{};
    levelKills = 0;
    levelScoreStart = bonus;
    levelCoinsStart = totalCoins;
    levelGemsStart = totalGems;
    levelDamageTaken = 0.f;
    resultNewBest = false;
    resultNewBestScore = false;
    resultNewBestTime = false;
    flow = flowSurgeTimer = flowPulse = 0.f;
    overdriveTimer = overdriveNotifyTimer = overdrivePulse = 0.f;
    overdrivesTriggered = 0;
    enemyShoveLatched = enemyShoveContact = false;
    exitBlocked = false;
    exitMessageTimer = 0.f;
    slowTimeTimer = 0.f;
    carCharges = rocketCharges = flamethrowerCharges =
        netCharges = catapultCharges = platformPullCharges = bridgeCharges =
        platformTypeCharges = slowTimeCharges = FEATURE_CHARGES_PER_LEVEL;
    worldTime = 0.f;
    levelElapsedTime = 0.f;
    fallingObjects.clear();
    blastEffects.clear();
    fallingSpawnTimer = 2.2f;
    audio.startMusic(level);
    arrived = false; invuln = 0; health = maxPlayerHealth(); damageSoundTimer = 0;
    landingSquashTimer = jumpStretchTimer = playerHurtTimer = 0.f;
    airRollTimer = 0.f;
    tornadoSpin = 0.f;
    respawnEffectTimer = checkpointPulseTimer = checkpointNotifyTimer = 0.f;
    platformParticles.clear();
    doubleJumpParticles.clear();
    doubleJumpThrustTimer = 0.f;
    airRollTimer = 0.f;
    tornadoSpin = 0.f;
    chestNotifyTimer = 0.f;
    killCombo = 0;
    killComboTimer = killComboPulse = 0.f;
    killComboPopups.clear();
    aetherMotes.clear();
    rivalSpawnedThisLevel = false; rivalSpawnTryTimer = 0; rivalMessageTimer = 0;
    rivalMessageSpeaker = "THE PURSUER";
    scroll = 0; titleTimer = 9.f; levelFlash = 1.f;
    carRiding = false; carPlatformIndex = -1;
    rocketRiding = false; rocketPlatformIndex = -1;
    fireActive = false; flameShots.clear(); playerFireShots.clear(); fireCooldown = 0.f;
    flamethrowerActive = false;
    saberSlashTimer = saberSlashCooldown = 0.f;
    netActive = false; netEnemyHeld = false; netTargetPlatform = -1;
    netCastTimer = netSlowTimer = 0.f;
    catapultActive = false; catapultTargetPlatform = -1;
    platformPullActive = false; platformPullTarget = -1;
    checkpointPlatform = -1;
    shieldTimer = speedTimer = jumpTimer = parachuteTimer = slowTimer = 0;
    freezeTimer = poisonTimer = poisonTickTimer = 0;
    maxAirJumps = (lv >= 5 ? 1 : 0) +
                  PlayerRoster::get(selectedCharacter).bonusAirJumps;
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
            y -= rf(PLATFORM_ROW_GAP_MIN, PLATFORM_ROW_GAP_MAX);
        }
    }
    applyHandcraftedSetPiece();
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
    ensureTeleportPair();
    ensureIntroPlatformActions();
    spawnPatrolEnemies();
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
    availableSpecies.reserve(unlockedSpeciesCount + 3);
    for (int k = 0; k < unlockedSpeciesCount; k++)
        availableSpecies.push_back(static_cast<JumperSpecies>(k));
    if (level >= 7) availableSpecies.push_back(JumperSpecies::TOXIC);
    if (level >= 9) availableSpecies.push_back(JumperSpecies::GALE);
    if (level >= 4) availableSpecies.push_back(JumperSpecies::BEE);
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
        } else if (j.species == JumperSpecies::BEE) {
            j.a.w = 34.f; j.a.h = 30.f;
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
    dispatchMythicScene(MythicScene::EventKind::LevelEntered, true);
}

void Game::Impl::spawnPlatform(Platform& p, float y, int sg, int row) {
    p = Platform();
    p.seg = sg;
    p.y = p.oldY = y;
    float x0 = ISLAND_W + sg * SEG_W;
    p.w = rf(110.f, std::max(90.f, 220.f - level * 7.f));
    const float usableWidth = SEG_W - 2.f * COLUMN_EDGE_GAP - p.w;
    p.x = p.baseX = x0 + COLUMN_EDGE_GAP + rf(0.f, usableWidth);

    std::vector<PType> avail;
    if (level >= 2 || (level == 1 && sg > 0)) avail.push_back(P_BROKEN);
    if (level >= 2 || (level == 1 && sg > 0)) avail.push_back(P_SPRING);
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
    if (level >= 2 && sg > 0 && sg % 3 == 2 && row == PER / 2) t = P_CHECKPOINT;
    p.t = t;
    if (t == P_NORMAL && rf(0.f, 1.f) < 0.18f) {
        p.hasBuilding = true;
        p.w = 270.f + rf(0.f, 60.f);
        const float buildingPlatformRange =
            SEG_W - 2.f * COLUMN_EDGE_GAP - p.w;
        p.x = p.baseX = x0 + COLUMN_EDGE_GAP + rf(0.f, buildingPlatformRange);
    }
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
    if (!(level == 1 && sg == 0) && t != P_SPIKE && t != P_BROKEN &&
        p.power == POWER_NONE &&
        (t == P_MOVING || t == P_TILTING || p.w < 128.f) &&
        rf(0.f, 1.f) < 0.14f) {
        p.gem = true;
        p.coin = false;
    }
    if (p.hasBuilding && t == P_NORMAL && rf(0.f, 1.f) < 0.32f) {
        p.hasChest = true;
        const float buildingSeed = hash01(
            p.baseX * 0.013f + static_cast<float>(p.seg + 1) * 11.31f);
        const bool buildingOnRight = hash01(buildingSeed * 29.f + 2.f) > 0.5f;
        p.chestOffset = p.w * (buildingOnRight ? 0.2f : 0.8f);

        const int rewardRoll = static_cast<int>(rng() % 100);
        if (rewardRoll < 55) {
            p.chestReward = ChestRewardType::COINS;
            p.chestAmount = 8 + static_cast<int>(rng() % 8);
        } else if (rewardRoll < 80) {
            p.chestReward = ChestRewardType::GEMS;
            p.chestAmount = 1 + static_cast<int>(rng() % 2);
        } else if (rewardRoll < 97) {
            p.chestReward = ChestRewardType::POWERUP;
            p.chestPower = static_cast<PowerType>(1 + rng() % 5);
        } else {
            p.chestReward = ChestRewardType::EXTRA_LIFE;
        }
    }
    maybeAssignPlatformAction(p);
}

void Game::Impl::maybeAssignPlatformAction(Platform& p) {
    if (p.t != P_NORMAL || p.fixed || p.seg < 0 || p.setpieceSlot > 0)
        return;
    // Machinery needs an uncluttered slab. Keeping it off collectible and
    // house platforms means the action never hides a reward or a door.
    if (p.hasBuilding || p.hasChest || p.coin || p.gem ||
        p.power != POWER_NONE || p.w < 112.f)
        return;

    const float seed = hash01(p.baseX * 0.021f + p.w * 0.014f +
                              static_cast<float>(p.seg + 2) * 9.13f +
                              p.y * 0.017f + static_cast<float>(level) * 0.73f);
    if (seed > 0.36f) return;

    int sameColumn = 0;
    for (const Platform& other : plats) {
        if (&other == &p || other.seg != p.seg) continue;
        if (other.action != PlatformAction::NONE) ++sameColumn;
    }
    // Four set pieces per column is plenty; the rest of the column remains a
    // clean platforming route instead of a wall of moving blades.
    if (sameColumn >= 4) return;

    const float kind = hash01(seed * 37.7f + 4.3f);
    p.action = kind < 0.12f ? PlatformAction::SWEEPER :
               kind < 0.23f ? PlatformAction::TURRET :
               kind < 0.34f ? PlatformAction::GEYSER :
               kind < 0.45f ? PlatformAction::FAN :
               kind < 0.56f ? PlatformAction::SPIKES :
               kind < 0.67f ? PlatformAction::CRUSHER :
               kind < 0.78f ? PlatformAction::ORBITER :
               kind < 0.89f ? PlatformAction::PENDULUM :
                              PlatformAction::VORTEX;
    p.actionLeft = hash01(seed * 71.3f + 2.1f) > 0.5f;
    p.actionPhase = hash01(seed * 13.1f + 8.7f) * 2.f * PI_F;
    p.actionCooldown = 0.35f + hash01(seed * 19.7f + 1.3f) * 1.8f;
    p.actionState = 0;
    p.actionTimer = 0.f;
    p.actionFlash = 0.f;
}

void Game::Impl::ensureIntroPlatformActions() {
    // Make sure the opening screen always teaches the hazard language: launch
    // vents and a gravity well on the first column, timed sweeps/traps and the
    // swinging pendulum on the second, then an orbiter just beyond.
    struct IntroRequest {
        PlatformAction action;
        int maxSegment;
        float targetY;
    };
    const IntroRequest requests[] = {
        {PlatformAction::GEYSER, 0, 350.f},
        {PlatformAction::FAN, 0, 520.f},
        {PlatformAction::TURRET, 0, 360.f},
        {PlatformAction::VORTEX, 0, 470.f},
        {PlatformAction::SWEEPER, 1, 620.f},
        {PlatformAction::SPIKES, 1, 430.f},
        {PlatformAction::CRUSHER, 1, 560.f},
        {PlatformAction::PENDULUM, 1, 480.f},
        {PlatformAction::ORBITER, 2, 500.f}
    };
    for (const IntroRequest& request : requests) {
        int bestIndex = -1;
        float bestCost = 1e9f;
        for (int i = 2; i < static_cast<int>(plats.size()); ++i) {
            const Platform& p = plats[i];
            if (p.t != P_NORMAL || p.fixed || p.seg < 0 ||
                p.seg > request.maxSegment || p.setpieceSlot > 0)
                continue;
            // Coins are fine: a launch vent or sweeping blade still reads
            // clearly on the slab, and the coin sits safely above the action.
            if (p.hasBuilding || p.hasChest || p.gem ||
                p.power != POWER_NONE || p.w < 112.f ||
                p.action != PlatformAction::NONE)
                continue;
            const float cost = std::fabs(p.y - request.targetY) +
                               static_cast<float>(p.seg) * 28.f +
                               std::fabs(p.x + p.w * 0.5f -
                                         (ISLAND_W + SEG_W * 0.5f)) * 0.05f;
            if (cost < bestCost) {
                bestCost = cost;
                bestIndex = i;
            }
        }
        if (bestIndex < 0) continue;
        Platform& p = plats[bestIndex];
        p.action = request.action;
        p.actionLeft = hash01(p.baseX * 0.047f + p.y * 0.019f) > 0.5f;
        p.actionPhase = hash01(p.baseX * 0.031f + p.y * 0.013f + level) * 2.f * PI_F;
        p.actionCooldown = 0.6f;
        p.actionState = 0;
        p.actionTimer = 0.f;
        p.actionFlash = 0.f;
    }
}

void Game::Impl::ensureTeleportPair() {
    // Teleports are a rare, one-use shortcut: one pair per level from level 4.
    // Random teleport spam is gone; these two pads are the only ones in the
    // world, and using either pad spends the pair for the rest of the level.
    if (level < 4) return;

    struct Candidate {
        int index;
        float centerX;
        float y;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(plats.size());
    for (int i = 2; i < static_cast<int>(plats.size()); ++i) {
        const Platform& p = plats[i];
        if (p.t != P_NORMAL || p.fixed || p.seg < 1 || p.seg >= nSeg - 1)
            continue;
        if (p.setpieceSlot > 0 || p.hasBuilding || p.hasChest || p.coin ||
            p.gem || p.power != POWER_NONE || p.action != PlatformAction::NONE)
            continue;
        if (p.w < 112.f || p.y < 260.f || p.y > WH - 360.f) continue;
        candidates.push_back({i, p.x + p.w * 0.5f, p.y});
    }
    if (candidates.size() < 2) return;

    int bestA = -1;
    int bestB = -1;
    float bestCost = 1e9f;
    constexpr float minDistance = 650.f;
    constexpr float maxDistance = 1900.f;
    constexpr float idealDistance = 1350.f;
    for (std::size_t a = 0; a < candidates.size(); ++a) {
        for (std::size_t b = a + 1; b < candidates.size(); ++b) {
            const float distance = std::fabs(candidates[a].centerX -
                                             candidates[b].centerX);
            if (distance < minDistance || distance > maxDistance) continue;
            const float heightDelta = std::fabs(candidates[a].y -
                                                candidates[b].y);
            if (heightDelta > 760.f) continue;
            float cost = std::fabs(distance - idealDistance) +
                         heightDelta * 0.25f;
            if (plats[candidates[a].index].seg ==
                plats[candidates[b].index].seg)
                cost += 450.f;
            if (cost < bestCost) {
                bestCost = cost;
                bestA = candidates[a].index;
                bestB = candidates[b].index;
            }
        }
    }
    if (bestA < 0 || bestB < 0) return;

    Platform& src = plats[bestA];
    Platform& dst = plats[bestB];
    src.t = P_TELEPORT;
    dst.t = P_TELEPORT;
    src.teleportSpent = dst.teleportSpent = false;
    src.tcool = dst.tcool = 0.f;
    src.flash = dst.flash = 0.f;
    src.phase = rf(0.f, 2.f * PI_F);
    dst.phase = rf(0.f, 2.f * PI_F);
}

void Game::Impl::applyHandcraftedSetPiece() {
    if (nSeg <= 0) return;
    // Each realm gets its own traversal landmark. These are deliberately placed
    // halfway through the ascent so players meet the local trial before the
    // prison citadel and final gate.
    const int segment = std::clamp((nSeg * 2) / 5 + (level - 1) % 3, 0, nSeg - 1);
    const int firstRow = PER / 2 - 2;
    static constexpr std::array<float, 6> centers{{0.24f, 0.34f, 0.44f, 0.56f, 0.66f, 0.76f}};
    static constexpr std::array<float, 6> widths{{142.f, 124.f, 120.f, 124.f, 126.f, 142.f}};
    for (int slot = 0; slot < static_cast<int>(centers.size()); ++slot) {
        Platform& p = plats[2 + segment * PER + firstRow + slot];
        const float segmentX = ISLAND_W + segment * SEG_W;
        p.x = p.baseX = segmentX + SEG_W * centers[slot] - widths[slot] * 0.5f;
        p.w = widths[slot];
        p.state = 0;
        p.timer = p.flash = 0.f;
        p.landPulse = 0.f;
        p.alpha = 1.f;
        p.solid = true;
        p.fixed = false;
        p.coin = false;
        p.gem = false;
        p.questRelic = false;
        p.power = POWER_NONE;
        p.hasBuilding = false;
        p.hasChest = false;
        p.amp = p.carry = 0.f;
        p.phase = 0.f;
        p.spd = 1.f;
        p.action = PlatformAction::NONE;
        p.actionState = 0;
        p.actionTimer = p.actionCooldown = p.actionFlash = 0.f;
        p.setpieceSlot = slot + 1;
        switch (slot) {
            case 0: p.t = P_CHECKPOINT; break;
            case 1:
                // The crossing changes by realm: shifting causeway, frozen
                // bridge, or unstable underworld stone.
                p.t = level % 3 == 0 ? P_TILTING : level >= 5 ? P_ICE : P_MOVING;
                p.amp = 22.f;
                p.spd = 0.9f;
                p.phase = static_cast<float>(segment) * 0.7f;
                break;
            case 2: p.t = level >= 7 ? P_BLINK : P_SPRING; break;
            case 3: p.t = level >= 8 ? P_SPIKE : P_TILTING; break;
            case 4:
                p.t = level >= 5 ? P_ICE : P_NORMAL;
                p.gem = true;
                p.questRelic = level <= static_cast<int>(MythicCampaign::realms.size());
                break;
            default: p.t = P_NORMAL; break;
        }
    }
}

void Game::Impl::spawnPatrolEnemies() {
    patrolEnemies.clear();
    if (!ENABLE_AIS) return;
    for (int segment = 1; segment < nSeg; segment += 3) {
        int platformIndex = -1;
        const int preferredRow = PER - 8;
        for (int offset = 0; offset < PER; ++offset) {
            const int row = (preferredRow + offset) % PER;
            const int candidate = 2 + segment * PER + row;
            const Platform& p = plats[candidate];
            if (p.t == P_NORMAL && p.w >= 132.f && p.setpieceSlot == 0 &&
                p.action == PlatformAction::NONE) {
                platformIndex = candidate;
                break;
            }
        }
        if (platformIndex < 0) continue;
        const Platform& platform = plats[platformIndex];
        PatrolEnemy enemy;
        enemy.platform = platformIndex;
        enemy.minX = platform.x + 23.f;
        enemy.maxX = platform.x + platform.w - 23.f;
        if (enemy.maxX - enemy.minX < 44.f) continue;
        enemy.direction = segment % 2 == 0 ? -1 : 1;
        enemy.speed = std::min(104.f, 68.f + level * 3.f);
        enemy.a.x = (enemy.minX + enemy.maxX) * 0.5f;
        enemy.a.y = platform.y;
        enemy.a.w = 32.f;
        enemy.a.h = 30.f;
        enemy.a.grounded = true;
        enemy.a.ground = platformIndex;
        patrolEnemies.push_back(enemy);
    }
}

void Game::Impl::updatePowerupTimers(float dt) {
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

void Game::Impl::updateGhost(float dt) {
    if (ghostLifeTimer <= 0) return;
    float targetX = pl.x - faceDir * 42.f;
    float targetY = pl.y + 8.f + std::sin(time * 4.f) * 7.f;
    float k = 1.f - std::exp(-9.f * dt);
    ghostX += (targetX - ghostX) * k;
    ghostY += (targetY - ghostY) * k;
}

void Game::Impl::updateHazards(float dt) {
    float rise = riseSpeed();
    for (Hazard& h : hazards) {
        h.x = h.baseX + std::sin(worldTime * h.speed + h.phase) * h.amp;
        h.y += rise * dt;
        if (h.y > WH + 60.f) h.y = 120.f + rf(0.f, 220.f);
    }
}

void Game::Impl::updatePursuitZone(float dt) {
    if (pursuitZone.warningTimer > 0.f) {
        pursuitZone.warningTimer = std::max(0.f, pursuitZone.warningTimer - dt);
        return;
    }
    pursuitZone.frontX = std::min(worldW, pursuitZone.frontX + PURSUIT_ZONE_SPEED * dt);
}

void Game::Impl::spawnFallingObject() {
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

void Game::Impl::spawnBlastParticles(float x, float y) {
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

void Game::Impl::damageHealth(float amount) {
    const float previousHealth = health;
    health = std::max(0.f, health - std::max(0.f, amount));
    const float lost = previousHealth - health;
    levelDamageTaken += lost;
    if (lost > 0.f) {
        playerHurtTimer = 0.24f;
        if (lost >= 4.f && !over && !arrived) {
            if (lost >= 10.f) flowSurgeTimer = 0.f;
            flow = std::max(0.f, flow - std::min(40.f, 12.f + lost * 0.6f));
            flowPulse = 0.f;
        }
    }
}

void Game::Impl::explodeFallingBomb(const FallingObject& object, bool canDamagePlayer) {
    constexpr float blastRadius = 112.f;
    blastEffects.push_back({object.x, object.y, blastRadius, 0.38f});
    spawnBlastParticles(object.x, object.y);
    const float dx = pl.x - object.x;
    const float dy = pl.y + pl.h * 0.5f - object.y;
    const float distance = std::sqrt(dx * dx + dy * dy);
    const bool playerHit = canDamagePlayer && !over && !arrived &&
                           distance <= blastRadius && invuln <= 0.f;
    const bool visible = std::fabs(object.x - (camX + W * 0.5f)) < W * 0.7f &&
                         std::fabs(object.y - (camY + H * 0.5f)) < H * 0.7f;
    if (playerHit && shieldTimer > 0.f) {
        hitPlayer();
        return;
    }
    if (playerHit)
        triggerImpact(0.9f, object.x, object.y, 0.05f, 1.f);
    else if (visible)
        triggerImpact(0.38f, object.x, object.y, 0.f, 0.35f);
    if (!playerHit) return;

    const float damage = 40.f * (1.f - 0.3f * distance / blastRadius);
    damageHealth(damage * incomingDamageScale());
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

void Game::Impl::awardCoins(int count) {
    const int previousCoinMilestones = totalCoins / 20;
    totalCoins += count;
    bonus += count * 20;
    lives = std::min(6, lives + totalCoins / 20 - previousCoinMilestones);
}

void Game::Impl::collectPowerup(PowerType power) {
    if (power == POWER_NONE) return;
    audio.play(SoundEffect::Powerup);
    if (power == POWER_SHIELD) shieldTimer = std::max(shieldTimer, 10.f);
    else if (power == POWER_SPEED) speedTimer = std::max(speedTimer, 8.f);
    else if (power == POWER_JUMP) jumpTimer = std::max(jumpTimer, 8.f);
    else if (power == POWER_PARACHUTE) parachuteTimer = std::max(parachuteTimer, 8.f);
    else if (power == POWER_HEALTH) health = std::min(maxPlayerHealth(), health + 30.f);
    bonus += 50;
}

void Game::Impl::updateFallingObjects(float dt, bool collideWithPlayer) {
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

void Game::Impl::updatePlatforms(float dt) {
    float rise = riseSpeed();
    scroll += rise * dt;
    for (auto& p : plats) {
        p.oldY = p.y;
        p.oldTilt = p.tilt;
        p.dx = 0;
        p.tcool -= dt; p.flash -= dt;
        p.landPulse = std::max(0.f, p.landPulse - dt * 3.1f);
        p.chestOpenTimer = std::max(0.f, p.chestOpenTimer - dt);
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
            spawnPlatform(p, lowest - rf(PLATFORM_ROW_GAP_MIN, PLATFORM_ROW_GAP_MAX),
                          p.seg, static_cast<int>(i - base));
        }
    }
}

float Game::Impl::platformSurfaceY(const Platform& p, float x, bool previous) const {
    if (p.t != P_TILTING) return previous ? p.oldY : p.y;
    const float centerY = previous ? p.oldY : p.y;
    const float angle = previous ? p.oldTilt : p.tilt;
    return centerY + std::sin(angle) * (x - (p.x + p.w * 0.5f));
}

float Game::Impl::platformSweeperX(const Platform& p) const {
    const float amplitude = std::max(8.f, p.w * 0.5f - 30.f);
    return p.x + p.w * 0.5f +
           std::sin(worldTime * 2.25f + p.actionPhase) * amplitude;
}

float Game::Impl::platformTurretX(const Platform& p) const {
    return p.actionLeft ? p.x + 21.f : p.x + p.w - 21.f;
}

float Game::Impl::platformGeyserStrength(const Platform& p) const {
    const float cycle = 3.4f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 2.30f || phase > 2.95f) return 0.f;
    const float local = phase - 2.30f;
    return std::clamp(std::min(local / 0.10f, (2.95f - phase) / 0.12f),
                      0.f, 1.f);
}

float Game::Impl::platformGeyserCharge(const Platform& p) const {
    const float cycle = 3.4f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.45f || phase > 2.30f) return 0.f;
    return std::clamp((phase - 1.45f) / 0.85f, 0.f, 1.f);
}

float Game::Impl::platformFanStrength(const Platform& p) const {
    const float cycle = 4.4f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 2.40f || phase > 4.00f) return 0.f;
    return std::clamp(std::min((phase - 2.40f) / 0.22f,
                               (4.00f - phase) / 0.25f),
                      0.f, 1.f);
}

float Game::Impl::platformFanCharge(const Platform& p) const {
    const float cycle = 4.4f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.80f || phase >= 2.40f) return 0.f;
    return std::clamp((phase - 1.80f) / 0.60f, 0.f, 1.f);
}

float Game::Impl::platformSpikeExtend(const Platform& p) const {
    const float cycle = 3.6f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.95f || phase > 2.95f) return 0.f;
    if (phase < 2.20f) return std::clamp((phase - 1.95f) / 0.25f, 0.f, 1.f);
    if (phase <= 2.65f) return 1.f;
    return std::clamp((2.95f - phase) / 0.30f, 0.f, 1.f);
}

float Game::Impl::platformSpikeWarning(const Platform& p) const {
    const float cycle = 3.6f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.50f || phase >= 1.95f) return 0.f;
    return std::clamp((phase - 1.50f) / 0.45f, 0.f, 1.f);
}

float Game::Impl::platformCrusherDrop(const Platform& p) const {
    const float cycle = 4.2f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 2.35f || phase > 3.50f) return 0.f;
    if (phase < 2.53f) {
        const float t = (phase - 2.35f) / 0.18f;
        return t * t;
    }
    if (phase <= 2.95f) return 1.f;
    const float t = (phase - 2.95f) / 0.55f;
    return 1.f - t * t * (3.f - 2.f * t);
}

float Game::Impl::platformCrusherCharge(const Platform& p) const {
    const float cycle = 4.2f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.60f || phase >= 2.35f) return 0.f;
    return std::clamp((phase - 1.60f) / 0.75f, 0.f, 1.f);
}

void Game::Impl::platformOrbiterPos(const Platform& p, float& x, float& y) const {
    const float angle = worldTime * 1.7f + p.actionPhase;
    const float radius = std::min(78.f, p.w * 0.33f);
    x = p.x + p.w * 0.5f + std::cos(angle) * radius;
    y = p.y + 42.f + std::sin(angle) * 16.f;
}

float Game::Impl::platformPendulumStrength(const Platform& p) const {
    const float cycle = 4.0f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 2.05f || phase >= 3.15f) return 0.f;
    return std::clamp(std::min((phase - 2.05f) / 0.08f,
                               (3.15f - phase) / 0.10f), 0.f, 1.f);
}

float Game::Impl::platformPendulumCharge(const Platform& p) const {
    const float cycle = 4.0f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.35f || phase >= 2.05f) return 0.f;
    return std::clamp((phase - 1.35f) / 0.70f, 0.f, 1.f);
}

void Game::Impl::platformPendulumPos(const Platform& p, float& x, float& y,
                                     float& angle) const {
    const float cycle = 4.0f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    const float side = p.actionLeft ? 1.f : -1.f;
    constexpr float amplitude = 0.92f;
    if (phase <= 2.05f) {
        const float creep = phase <= 1.35f
            ? 0.f : (phase - 1.35f) / 0.70f;
        angle = side * amplitude * (1.f + 0.05f * creep);
        if (phase <= 1.35f)
            angle += std::sin(worldTime * 2.4f + p.actionPhase) * 0.018f;
    } else if (phase <= 3.15f) {
        const float t = std::clamp((phase - 2.05f) / 1.10f, 0.f, 1.f);
        angle = side * amplitude * std::cos(PI_F * t);
    } else {
        const float t = std::clamp((phase - 3.15f) / 0.85f, 0.f, 1.f);
        const float eased = t * t * (3.f - 2.f * t);
        angle = side * amplitude * (2.f * eased - 1.f);
    }
    const float pivotX = p.x + p.w * 0.5f;
    const float pivotY = p.y + 186.f;
    constexpr float armLength = 140.f;
    x = pivotX + std::sin(angle) * armLength;
    y = pivotY - std::cos(angle) * armLength;
}

void Game::Impl::platformVortexCore(const Platform& p, float& x, float& y) const {
    x = p.x + p.w * 0.5f;
    y = p.y + 26.f;
}

float Game::Impl::platformVortexStrength(const Platform& p) const {
    const float cycle = 4.6f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 2.45f || phase >= 3.85f) return 0.f;
    return std::clamp(std::min((phase - 2.45f) / 0.14f,
                               (3.85f - phase) / 0.22f), 0.f, 1.f);
}

float Game::Impl::platformVortexCharge(const Platform& p) const {
    const float cycle = 4.6f;
    const float phase = std::fmod(worldTime + p.actionPhase, cycle);
    if (phase <= 1.70f || phase >= 2.45f) return 0.f;
    return std::clamp((phase - 1.70f) / 0.75f, 0.f, 1.f);
}

void Game::Impl::updatePlatformActions(float dt) {
    constexpr float turretChargeTime = 0.68f;
    for (Platform& p : plats) {
        if (p.action == PlatformAction::NONE) continue;
        p.actionFlash = std::max(0.f, p.actionFlash - dt * 3.8f);
        p.actionCooldown = std::max(0.f, p.actionCooldown - dt);
        if (p.action == PlatformAction::TURRET) {
            if (!p.solid || p.t != P_NORMAL) {
                p.actionState = 0;
                p.actionTimer = 0.f;
                continue;
            }
            if (over || arrived || openingMessageTimer > 0.f) {
                p.actionState = 0;
                p.actionTimer = 0.f;
                continue;
            }
            const float turretX = platformTurretX(p);
            const float aimX = pl.x - turretX;
            const float aimY = (pl.y + pl.h * 0.45f) - (p.y + 23.f);
            const bool inRange = std::fabs(aimX) < 560.f &&
                                 std::fabs(aimY) < 360.f;
            if (p.actionState == 0) {
                if (p.actionCooldown <= 0.f && inRange) {
                    p.actionState = 1;
                    p.actionTimer = 0.f;
                }
                continue;
            }
            if (!inRange) {
                p.actionState = 0;
                p.actionTimer = 0.f;
                p.actionCooldown = 0.45f;
                continue;
            }
            p.actionTimer += dt;
            if (p.actionTimer < turretChargeTime) continue;
            const float muzzleX = turretX + (aimX >= 0.f ? 13.f : -13.f);
            const float muzzleY = p.y + 24.f;
            float shotX = pl.x - muzzleX;
            float shotY = (pl.y + pl.h * 0.5f) - muzzleY;
            const float length = std::max(1.f, std::sqrt(shotX * shotX + shotY * shotY));
            shotX /= length;
            shotY /= length;
            constexpr float runeShotSpeed = 300.f;
            EnemyProjectile shot;
            shot.type = EnemyProjectileType::RUNE;
            shot.x = muzzleX + shotX * 10.f;
            shot.y = muzzleY + shotY * 10.f;
            shot.vx = shotX * runeShotSpeed;
            shot.vy = shotY * runeShotSpeed;
            shot.lifetime = 3.8f;
            if (enemyProjectiles.size() < 160) enemyProjectiles.push_back(shot);
            p.actionState = 0;
            p.actionTimer = 0.f;
            p.actionCooldown = 2.25f;
            p.actionFlash = 1.f;
            const float screenX = turretX - camX;
            const float screenY = SY(p.y);
            if (screenX > -40.f && screenX < W + 40.f &&
                screenY > -80.f && screenY < H + 80.f)
                audio.play(SoundEffect::RuneShot);
            continue;
        }
        if (p.action == PlatformAction::SWEEPER ||
            p.action == PlatformAction::GEYSER ||
            p.action == PlatformAction::ORBITER)
            continue;
        if (!p.solid || p.t != P_NORMAL || over || arrived ||
            openingMessageTimer > 0.f) {
            p.actionState = 0;
            continue;
        }
        const float viewX = p.x + p.w * 0.5f;
        const float screenY = SY(p.y + 30.f);
        const bool onScreen = p.x + p.w > camX - 60.f &&
                              p.x < camX + W + 60.f &&
                              screenY > -260.f && screenY < H + 120.f;
        if (p.action == PlatformAction::FAN) {
            if (platformFanStrength(p) > 0.f) {
                if (p.actionState == 0) {
                    p.actionState = 1;
                    if (onScreen) audio.play(SoundEffect::FanUpdraft);
                }
            } else {
                p.actionState = 0;
            }
        } else if (p.action == PlatformAction::SPIKES) {
            if (platformSpikeExtend(p) > 0.f) {
                if (p.actionState == 0) {
                    p.actionState = 1;
                    p.actionFlash = 1.f;
                    if (onScreen) audio.play(SoundEffect::SpikeTrap);
                }
            } else {
                p.actionState = 0;
            }
        } else if (p.action == PlatformAction::CRUSHER) {
            if (platformCrusherDrop(p) >= 0.86f) {
                if (p.actionState == 0) {
                    p.actionState = 1;
                    p.actionFlash = 1.f;
                    if (onScreen) {
                        audio.play(SoundEffect::CrusherSlam);
                        triggerImpact(0.34f, viewX, p.y + 24.f, 0.014f, 0.f);
                        spawnPlatformBurst(p, viewX, p.y + 4.f, 24.f, 8, 0.8f, true);
                    }
                }
            } else {
                p.actionState = 0;
            }
        } else if (p.action == PlatformAction::PENDULUM) {
            if (platformPendulumStrength(p) > 0.f) {
                if (p.actionState == 0) {
                    p.actionState = 1;
                    if (onScreen) audio.play(SoundEffect::PendulumWhoosh);
                }
            } else {
                p.actionState = 0;
            }
        } else if (p.action == PlatformAction::VORTEX) {
            if (platformVortexStrength(p) > 0.f) {
                if (p.actionState == 0) {
                    p.actionState = 1;
                    if (onScreen) audio.play(SoundEffect::VortexPull);
                }
            } else {
                p.actionState = 0;
            }
        }
    }
}

bool Game::Impl::collidePlatformActions(float dt) {
    if (over || arrived) return false;
    for (Platform& p : plats) {
        if (p.action == PlatformAction::NONE || !p.solid || p.t != P_NORMAL)
            continue;
        if (p.action == PlatformAction::SWEEPER) {
            const float bladeX = platformSweeperX(p);
            const float bladeY = p.y + 13.f;
            if (std::fabs(pl.x - bladeX) < pl.w * 0.5f + 12.f &&
                pl.y < bladeY + 14.f && pl.y + pl.h > bladeY - 14.f) {
                const float side = pl.x >= bladeX ? 1.f : -1.f;
                pl.vx = side * 310.f;
                pl.vy = std::max(pl.vy, 240.f);
                pl.grounded = false;
                pl.ground = -1;
                p.actionFlash = 1.f;
                spawnPlatformBurst(p, bladeX, p.y + 9.f, 18.f, 6, 0.85f, true);
                if (p.actionCooldown <= 0.f) {
                    p.actionCooldown = 0.55f;
                    if (applyContactDamageAmount(16.f)) return true;
                }
            }
        } else if (p.action == PlatformAction::GEYSER) {
            const float strength = platformGeyserStrength(p);
            if (strength <= 0.f) continue;
            const float ventX = p.x + p.w * 0.5f;
            const bool inColumn = std::fabs(pl.x - ventX) < 26.f &&
                                  pl.y > p.y - 8.f && pl.y < p.y + 190.f;
            if (!inColumn || pl.vy >= 980.f) continue;
            pl.vy = 1140.f;
            pl.grounded = false;
            pl.ground = -1;
            jumping = false;
            jbuf = 0.f;
            airJumps = maxAirJumps;
            jumpStretchTimer = 0.2f;
            airRollTimer = AIRBORNE_ROLL_DURATION;
            tornadoSpin = 0.f;
            if (p.actionCooldown <= 0.f) {
                p.actionFlash = 1.f;
                audio.play(SoundEffect::Geyser);
                triggerImpact(0.42f, pl.x, pl.y + 4.f, 0.f, 0.35f);
                spawnPlatformBurst(p, ventX, p.y + 3.f, 24.f, 14, 1.1f, true);
                p.actionCooldown = 0.12f;
            }
        } else if (p.action == PlatformAction::FAN) {
            const float strength = platformFanStrength(p);
            if (strength <= 0.f) continue;
            const float ventX = p.x + p.w * 0.5f;
            if (std::fabs(pl.x - ventX) < 34.f &&
                pl.y >= p.y - 6.f && pl.y < p.y + 248.f) {
                // Stay planted on the slab while the wind ramps up; physics
                // lifts the player off naturally once the updraft overcomes
                // gravity, so a rising platform can never strand them below.
                if (pl.vy > 0.f) jumping = false;
                pl.vy = std::min(pl.vy + 2750.f * strength * dt, 390.f);
                pl.vx += std::clamp((ventX - pl.x) * 90.f, -26.f, 26.f) *
                         strength * dt;
            }
        } else if (p.action == PlatformAction::SPIKES) {
            const float extend = platformSpikeExtend(p);
            if (extend <= 0.50f) continue;
            const float centerX = p.x + p.w * 0.5f;
            const float halfStrip = std::min(38.f, p.w * 0.28f);
            const float tipY = p.y + 17.f * extend;
            if (std::fabs(pl.x - centerX) < halfStrip + pl.w * 0.25f &&
                pl.y < tipY && pl.y + pl.h > p.y - 2.f) {
                if (p.actionCooldown <= 0.f) {
                    p.actionCooldown = 0.80f;
                    p.actionFlash = 1.f;
                    if (applyContactDamageAmount(11.f)) return true;
                    pl.vy = std::max(pl.vy, 250.f);
                    pl.grounded = false;
                    pl.ground = -1;
                    jumping = false;
                    triggerImpact(0.24f, pl.x, p.y + 4.f, 0.f, 0.08f);
                }
            }
        } else if (p.action == PlatformAction::CRUSHER) {
            const float drop = platformCrusherDrop(p);
            if (drop <= 0.86f) continue;
            const float centerX = p.x + p.w * 0.5f;
            const float headHalf = std::min(30.f, p.w * 0.20f);
            const float bottom = p.y + 20.f + (1.f - drop) * 128.f;
            const float top = bottom + 26.f;
            if (std::fabs(pl.x - centerX) < headHalf + pl.w * 0.35f &&
                pl.y + pl.h > bottom && pl.y < top) {
                if (p.actionCooldown <= 0.f) {
                    p.actionCooldown = 0.90f;
                    p.actionFlash = 1.f;
                    if (applyContactDamageAmount(15.f)) return true;
                    const float side = pl.x >= centerX ? 1.f : -1.f;
                    pl.vx = side * 220.f;
                    pl.vy = std::max(pl.vy, 180.f);
                    pl.grounded = false;
                    pl.ground = -1;
                    jumping = false;
                    triggerImpact(0.32f, pl.x, p.y + 10.f, 0.01f, 0.06f);
                }
            }
        } else if (p.action == PlatformAction::ORBITER) {
            float orbX = 0.f, orbY = 0.f;
            platformOrbiterPos(p, orbX, orbY);
            if (std::fabs(pl.x - orbX) < pl.w * 0.5f + 10.f &&
                std::fabs(pl.y + pl.h * 0.5f - orbY) < pl.h * 0.5f + 10.f) {
                if (p.actionCooldown <= 0.f) {
                    p.actionCooldown = 0.85f;
                    p.actionFlash = 1.f;
                    if (applyContactDamageAmount(9.f)) return true;
                    const float side = pl.x >= orbX ? 1.f : -1.f;
                    pl.vx = side * 70.f;
                    pl.vy = std::max(pl.vy, 120.f);
                    pl.grounded = false;
                    pl.ground = -1;
                    jumping = false;
                    triggerImpact(0.22f, orbX, orbY, 0.f, 0.06f);
                }
            }
        } else if (p.action == PlatformAction::PENDULUM) {
            const float strength = platformPendulumStrength(p);
            if (strength <= 0.20f) continue;
            float bobX = 0.f, bobY = 0.f, armAngle = 0.f;
            platformPendulumPos(p, bobX, bobY, armAngle);
            if (std::fabs(pl.x - bobX) < pl.w * 0.5f + 14.f &&
                pl.y < bobY + 14.f && pl.y + pl.h > bobY - 14.f) {
                if (p.actionCooldown <= 0.f) {
                    p.actionCooldown = 0.85f;
                    p.actionFlash = 1.f;
                    if (applyContactDamageAmount(13.f)) return true;
                    const float pushDir = p.actionLeft ? -1.f : 1.f;
                    pl.vx = pushDir * 255.f;
                    pl.vy = std::max(pl.vy, 210.f);
                    pl.grounded = false;
                    pl.ground = -1;
                    jumping = false;
                    triggerImpact(0.30f, bobX, bobY, 0.f, 0.06f);
                    spawnPlatformBurst(p, bobX, bobY, 18.f, 7, 0.85f, true);
                }
            }
        } else if (p.action == PlatformAction::VORTEX) {
            const float strength = platformVortexStrength(p);
            if (strength <= 0.f) continue;
            float coreX = 0.f, coreY = 0.f;
            platformVortexCore(p, coreX, coreY);
            const float playerCy = pl.y + pl.h * 0.5f;
            const float dx = coreX - pl.x;
            const float dy = coreY - playerCy;
            const float dist = std::sqrt(dx * dx + dy * dy);
            constexpr float pullRadius = 190.f;
            if (dist >= pullRadius || dist <= 0.01f) continue;
            const float proximity = 1.f - 0.5f * dist / pullRadius;
            const float pullSpeed = 135.f * strength * proximity;
            pl.x = std::clamp(pl.x + (dx / dist) * pullSpeed * dt,
                              pl.w * 0.5f, worldW - pl.w * 0.5f);
            if (!pl.grounded) {
                pl.vx += (dx / dist) * 140.f * strength * dt;
                pl.vy += (dy / dist) * 90.f * strength * dt;
            }
            if (dist < 30.f && p.actionCooldown <= 0.f) {
                p.actionCooldown = 0.95f;
                p.actionFlash = 1.f;
                if (applyContactDamageAmount(10.f)) return true;
                const float pushX = dist > 0.01f ? -dx / dist
                                                 : (faceDir >= 0 ? -1.f : 1.f);
                const float pushY = dist > 0.01f ? -dy / dist : 1.f;
                pl.vx = pushX * 235.f;
                pl.vy = std::max(pl.vy, 190.f + std::max(0.f, pushY) * 40.f);
                pl.grounded = false;
                pl.ground = -1;
                jumping = false;
                triggerImpact(0.32f, coreX, coreY, 0.f, 0.05f);
                spawnPlatformBurst(p, coreX, coreY, 20.f, 8, 0.9f, true);
            }
        }
    }
    return false;
}

void Game::Impl::physics(Actor& a, float dt, bool& bounced) {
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

float Game::Impl::approach(float v, float target, float d) {
    return v < target ? std::min(v + d, target) : std::max(v - d, target);
}

void Game::Impl::tryTeleport(Actor& a, int idx) {
    Platform& src = plats[idx];
    if (src.tcool > 0 || src.teleportSpent) return;
    std::vector<int> c;
    for (int i = 2; i < (int)plats.size(); i++) {
        const Platform& q = plats[i];
        if (i != idx && q.t == P_TELEPORT && !q.teleportSpent && q.solid &&
            q.tcool <= 0 && q.y > 80.f && q.y < WH - 260.f &&
            std::fabs(q.x - src.x) < 2000.f && std::fabs(q.x - src.x) > 250.f) c.push_back(i);
    }
    if (c.empty()) return;
    int d = c[rng() % c.size()];
    Platform& dst = plats[d];
    a.x = dst.x + dst.w * 0.5f; a.y = dst.y; a.vy = 0; a.vx = 0;
    a.grounded = true; a.ground = d;
    src.tcool = dst.tcool = 1.0f;
    src.teleportSpent = dst.teleportSpent = true;
    src.flash = dst.flash = 0.4f;
    src.landPulse = dst.landPulse = 1.f;
    spawnPlatformBurst(src, src.x + src.w * 0.5f, src.y + 2.f,
                       src.w * 0.25f, 10, 0.9f, true);
    spawnPlatformBurst(dst, dst.x + dst.w * 0.5f, dst.y + 2.f,
                       dst.w * 0.25f, 12, 1.f, true);
    if (&a == &pl) audio.play(SoundEffect::Teleport);
    if (&a == &pl) mythicUsedPortalThisLevel = true;
}

void Game::Impl::updatePlayer(float dt) {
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
    if (carEdge && carCharges > 0 && !arrived && !over) {
        summonSpacecar();
        if (carRiding) {
            updateSpacecar(dt);
            return;
        }
    }
    if (rocketEdge && rocketCharges > 0 && !arrived && !over) {
        launchRocket();
        if (rocketRiding) {
            updateRocket(dt);
            return;
        }
    }

    float in = (right ? 1.f : 0.f) - (left ? 1.f : 0.f);
    if (in != 0) faceDir = in > 0 ? 1 : -1;
    if (catapultEdge && catapultCharges > 0 && !arrived && !over && startCatapult()) {
        updateCatapult(dt);
        return;
    }
    if (platformPullEdge && platformPullCharges > 0 && !arrived && !over) startPlatformPull();
    if (bridgeEdge && bridgeCharges > 0 && !arrived && !over) createTemporaryBridge();
    if (fireEdge && fireCooldown <= 0.f && !arrived && !over) {
        const PlayerRoster::Profile& weapon = PlayerRoster::get(selectedCharacter);
        fireCooldown = weapon.fireCooldown;
        fireActive = true; fireTimer = 0.14f;
        fireDir = faceDir;
        fireX = pl.x + fireDir * (pl.w * 0.5f + 12.f);
        fireY = pl.y + pl.h * 0.55f;
        const int pelletCount = weapon.firePellets;
        for (int pellet = 0; pellet < pelletCount; ++pellet) {
            const float spread = (static_cast<float>(pellet) -
                                  static_cast<float>(pelletCount - 1) * 0.5f) * 17.f;
            playerFireShots.push_back({fireX, fireY + spread, 1.8f, fireDir,
                                       weapon.fireSpeed});
        }
        audio.play(SoundEffect::FireShot);
    }
    if (flamethrowerEdge && flamethrowerCharges > 0 && !arrived && !over) {
        --flamethrowerCharges; flamethrowerActive = true;
        flamethrowerTimer = 4.f; flameShotCooldown = 0;
        flamethrowerDir = faceDir;
        audio.play(SoundEffect::Flamethrower);
    }
    if (netEdge && !arrived && !over) {
        if (netEnemyHeld) {
            throwCaughtEnemy();
        } else if (netCharges > 0 && !catchEnemyWithNet() && startNetGrapple()) {
            updateNetGrapple(dt);
            return;
        }
    }
    bool ice = pl.grounded && pl.ground >= 0 && plats[pl.ground].t == P_ICE;
    float speedScale = (speedTimer > 0 ? 1.45f : 1.f) * (slowTimer > 0 ? 0.62f : 1.f);
    float maxSpeed = P_SPEED * speedScale * PlayerRoster::get(selectedCharacter).speedScale;
    float acc = pl.grounded ? (ice ? 320.f : 3400.f) : 2400.f;
    if (freezeTimer > 0.f) pl.vx = 0.f;
    else pl.vx = approach(pl.vx, in * maxSpeed, acc * speedScale * dt);

    if (pl.grounded) { coyote = 0.10f; airJumps = maxAirJumps; jumping = false; }
    if (pl.grounded) {
        airRollTimer = 0.f;
        tornadoSpin = 0.f;
    } else {
        coyote -= dt;
        airRollTimer = std::max(0.f, airRollTimer - dt);
        if (pl.vy < 0.f)
            tornadoSpin -= TORNADO_SPIN_SPEED * dt;
        else
            tornadoSpin = 0.f;
    }
    if (jumpEdge && freezeTimer <= 0.f) jbuf = 0.10f; else jbuf -= dt;

    if (downEdge && pl.grounded && freezeTimer <= 0.f) {
        pl.drop = 0.25f; pl.grounded = false; pl.ground = -1; coyote = 0;
        audio.play(SoundEffect::Drop);
    }
    if (freezeTimer <= 0.f && jbuf > 0 && coyote > 0) {
        pl.vy = JUMP_V * (jumpTimer > 0 ? 1.24f : 1.f); coyote = 0; jbuf = 0; jumping = true;
        pl.grounded = false; pl.ground = -1;
        jumpStretchTimer = 0.18f;
        airRollTimer = AIRBORNE_ROLL_DURATION;
        tornadoSpin = 0.f;
        audio.play(SoundEffect::Jump);
        triggerImpact(0.38f, pl.x, pl.y, 0.f, 0.f);
    } else if (freezeTimer <= 0.f && jumpEdge && coyote <= 0 && airJumps > 0) {
        pl.vy = JUMP_V * (jumpTimer > 0 ? 1.24f : 0.92f); airJumps--; jumping = true;
        jumpStretchTimer = 0.18f;
        airRollTimer = AIRBORNE_ROLL_DURATION;
        tornadoSpin = 0.f;
        triggerDoubleJumpThrust();
        audio.play(SoundEffect::Jump);
        triggerImpact(0.32f, pl.x, pl.y, 0.f, 0.f);
    }
    if (!jumpHeld && jumping && pl.vy > 630.f) pl.vy = 630.f;

    const float impactSpeed = std::max(0.f, -pl.vy);
    bool wasG = pl.grounded, bounced = false;
    if (pl.grounded && in != 0) {
        footstepTimer -= dt;
        if (footstepTimer <= 0) {
            audio.play(SoundEffect::Footstep);
            if (pl.ground >= 0 && pl.ground < static_cast<int>(plats.size())) {
                const Platform& step = plats[pl.ground];
                spawnPlatformBurst(step, pl.x - faceDir * 5.f, pl.y + 0.5f,
                                   7.f, 2, 0.34f, false);
            }
            footstepTimer = 0.34f;
        }
    } else {
        footstepTimer = 0;
    }
    physics(pl, dt, bounced);
    if (bounced) {
        jumping = false;
        triggerImpact(0.7f, pl.x, pl.y, 0.025f, 0.7f);
        for (int i = 2; i < static_cast<int>(plats.size()); ++i) {
            Platform& spring = plats[i];
            if (spring.t != P_SPRING || std::fabs(pl.y - spring.y) > 8.f) continue;
            if (pl.x + pl.w * 0.4f <= spring.x ||
                pl.x - pl.w * 0.4f >= spring.x + spring.w) continue;
            spring.landPulse = 1.f;
            spawnPlatformBurst(spring, pl.x, pl.y + 2.f,
                               spring.w * 0.24f, 13, 1.f, true);
            break;
        }
    }
    if (!wasG && pl.grounded) {
        landingSquashTimer = 0.22f;
        audio.play(SoundEffect::Land);
        if (pl.ground >= 0 && pl.ground < static_cast<int>(plats.size())) {
            Platform& landed = plats[pl.ground];
            mythicUsedSpringThisLevel |= landed.t == P_SPRING;
            mythicCrossedMovingPlatformThisLevel |=
                landed.t == P_MOVING || landed.t == P_TILTING;
            mythicTouchedLandmarkThisLevel |= landed.setpieceSlot > 0;
            const float landStrength = std::clamp(0.4f + impactSpeed / 1500.f, 0.4f, 1.f);
            landed.landPulse = std::max(landed.landPulse, landStrength);
            spawnPlatformBurst(landed, pl.x, pl.y + 1.f,
                               impactSpeed > 700.f ? 28.f : 20.f,
                               impactSpeed > 700.f ? 10 : 6,
                               landStrength, false);
        }
        if (impactSpeed > 480.f) {
            const float strength = std::clamp(impactSpeed / 1500.f, 0.2f, 0.58f);
            triggerImpact(strength, pl.x, pl.y,
                          impactSpeed > 1050.f ? 0.018f : 0.f,
                          impactSpeed > 900.f ? 0.45f : 0.f);
        }
    }

    if (collidePlatformActions(dt)) return;

    if (pl.grounded && pl.ground >= 0) {
        Platform& p = plats[pl.ground];
        mythicUsedSpringThisLevel |= p.t == P_SPRING;
        mythicCrossedMovingPlatformThisLevel |= p.t == P_MOVING || p.t == P_TILTING;
        mythicTouchedLandmarkThisLevel |= p.setpieceSlot > 0;
        if (p.t == P_CHECKPOINT && checkpointPlatform != pl.ground) {
            checkpointPlatform = pl.ground;
            p.fixed = true;
            p.landPulse = 1.f;
            bonus += 150;
            checkpointCueX = p.x + p.w * 0.5f;
            checkpointCueY = p.y;
            spawnPlatformBurst(p, p.x + p.w * 0.5f, p.y + 2.f,
                               p.w * 0.30f, 18, 1.f, true);
            checkpointPulseTimer = 1.25f;
            checkpointNotifyTimer = 2.5f;
            rivalMessage = MythicDialogue::choose(
                level, MythicDialogue::Speaker::WAYFARER,
                MythicDialogue::Event::CHECKPOINT,
                static_cast<unsigned>(checkpointPlatform + level)).data();
            rivalMessageSpeaker = "THE GOD OF THE WAY";
            rivalMessageTimer = 3.2f;
            dispatchMythicScene(MythicScene::EventKind::SafeSurfaceReached);
            recordMythicContractBeat(1);
            triggerImpact(0.28f, checkpointCueX, checkpointCueY, 0.f, 0.f);
            audio.play(SoundEffect::Checkpoint);
        }
        if (p.t == P_TELEPORT && !wasG) tryTeleport(pl, pl.ground);
        if (p.t == P_SPIKE && applyContactDamage(SPIKE_DAMAGE_RATE, dt)) return;
    }
    if (pl.y + pl.h > CEIL_Y) { hitPlayer(true); return; }
    if (pl.y < LAVA_Y) { hitPlayer(true); return; }
    mythicChangedElevationThisLevel |= std::fabs(pl.y - SAFE_Y) > 120.f;
}

bool Game::Impl::selectablePlatform(int index) const {
    if (index < 2 || index >= static_cast<int>(plats.size())) return false;
    const Platform& p = plats[index];
    float alpha = p.t == P_BROKEN && p.state == 2 ? std::max(0.f, 1.f - p.timer * 1.6f) : p.alpha;
    return alpha > 0.1f && p.t != P_CAR_PLATFORM && p.t != P_PRISON &&
        p.t != P_CHECKPOINT && p.t != P_BRIDGE && p.t != P_TELEPORT;
}

int Game::Impl::hoveredPlatformIndex() const {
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

bool Game::Impl::randomizeSelectedPlatform() {
    int index = hoveredPlatformIndex();
    if (index < 0) return false;
    Platform& p = plats[index];
    std::vector<PType> types{P_NORMAL, P_BROKEN, P_SPRING, P_ICE, P_CONVEYOR, P_BLINK, P_SPIKE, P_MOVING, P_TILTING};
    types.erase(std::remove(types.begin(), types.end(), p.t), types.end());
    if (types.empty()) return false;

    p.t = types[rng() % types.size()];
    p.solid = true; p.stood = false;
    p.state = 0; p.timer = 0; p.tcool = 0; p.flash = 0; p.alpha = 1.f;
    p.teleportSpent = false;
    p.landPulse = 0.f;
    p.tilt = p.oldTilt = p.tiltVelocity = 0.f;
    p.carry = 0; p.amp = 0; p.spd = 1.f; p.phase = 0; p.dx = 0;
    p.action = PlatformAction::NONE;
    p.actionState = 0;
    p.actionTimer = p.actionCooldown = p.actionFlash = 0.f;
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
    --platformTypeCharges;
    audio.play(SoundEffect::PlatformTypeChange);
    return true;
}

void Game::Impl::summonSpacecar() {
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
    --carCharges; carRiding = true;
    pl.vx = pl.vy = 0;
    pl.grounded = false; pl.ground = -1;
    audio.play(SoundEffect::Spacecar);
}

void Game::Impl::updateSpacecar(float dt) {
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

void Game::Impl::launchRocket() {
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
    --rocketCharges; rocketRiding = true;
    pl.vx = pl.vy = 0;
    pl.grounded = false; pl.ground = -1;
    audio.play(SoundEffect::Rocket);
}

void Game::Impl::updateRocket(float dt) {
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

bool Game::Impl::startNetGrapple() {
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
    --netCharges; netActive = true;
    pl.vx = pl.vy = 0;
    pl.grounded = false; pl.ground = -1;
    audio.play(SoundEffect::NetGrapple);
    return true;
}

bool Game::Impl::catchEnemyWithNet() {
    constexpr float maxForwardDistance = 180.f;
    constexpr float maxVerticalDistance = 105.f;
    int bestJumper = -1;
    int bestPatrol = -1;
    float bestCost = std::numeric_limits<float>::max();
    const auto consider = [&](const Actor& actor, int jumperIndex, int patrolIndex) {
        const float dx = (actor.x - pl.x) * faceDir;
        const float dy = std::fabs((actor.y + actor.h * 0.5f) -
                                   (pl.y + pl.h * 0.55f));
        if (dx < -18.f || dx > maxForwardDistance || dy > maxVerticalDistance) return;
        const float cost = dx + dy * 0.8f;
        if (cost < bestCost) {
            bestCost = cost;
            bestJumper = jumperIndex;
            bestPatrol = patrolIndex;
        }
    };

    for (int i = 0; i < static_cast<int>(jumpers.size()); ++i) {
        const Jumper& jumper = jumpers[i];
        if (jumper.dead || jumper.guardian || jumper.netCaptured || jumper.netThrown)
            continue;
        consider(jumper.a, i, -1);
    }
    for (int i = 0; i < static_cast<int>(patrolEnemies.size()); ++i) {
        const PatrolEnemy& enemy = patrolEnemies[i];
        if (enemy.dead || enemy.netCaptured || enemy.netThrown) continue;
        consider(enemy.a, -1, i);
    }
    if (bestJumper < 0 && bestPatrol < 0) return false;

    if (bestJumper >= 0) {
        Jumper& target = jumpers[bestJumper];
        netCastStartX = pl.x + faceDir * pl.w * 0.3f;
        netCastStartY = pl.y + pl.h * 0.65f;
        target.netCaptured = true;
        target.a.vx = target.a.vy = 0.f;
        target.a.grounded = false;
        target.a.ground = -1;
    } else {
        PatrolEnemy& target = patrolEnemies[bestPatrol];
        netCastStartX = pl.x + faceDir * pl.w * 0.3f;
        netCastStartY = pl.y + pl.h * 0.65f;
        target.netCaptured = true;
        target.a.vx = target.a.vy = 0.f;
        target.a.grounded = false;
        target.a.ground = -1;
    }
    --netCharges;
    netEnemyHeld = true;
    netCastTimer = 0.38f;
    netSlowTimer = 0.42f;
    audio.play(SoundEffect::NetGrapple);
    return true;
}

void Game::Impl::throwCaughtEnemy() {
    const float throwSpeed = 820.f;
    const float throwLift = 520.f;
    for (Jumper& jumper : jumpers) {
        if (!jumper.netCaptured) continue;
        jumper.netCaptured = false;
        jumper.netThrown = true;
        jumper.netThrowTimer = 0.9f;
        jumper.a.vx = faceDir * throwSpeed;
        jumper.a.vy = throwLift;
        jumper.a.grounded = false;
        jumper.a.ground = -1;
        netEnemyHeld = false;
        netCastTimer = 0.f;
        audio.play(SoundEffect::NetGrapple);
        return;
    }
    for (PatrolEnemy& enemy : patrolEnemies) {
        if (!enemy.netCaptured) continue;
        enemy.netCaptured = false;
        enemy.netThrown = true;
        enemy.netThrowTimer = 0.9f;
        enemy.a.vx = faceDir * throwSpeed;
        enemy.a.vy = throwLift;
        enemy.a.grounded = false;
        enemy.a.ground = -1;
        netEnemyHeld = false;
        netCastTimer = 0.f;
        audio.play(SoundEffect::NetGrapple);
        return;
    }
    netEnemyHeld = false;
}

void Game::Impl::updateNetEnemies(float dt) {
    netCastTimer = std::max(0.f, netCastTimer - dt);
    const auto carry = [&](Actor& actor) {
        actor.x = pl.x + faceDir * (pl.w * 0.55f + actor.w * 0.4f);
        actor.y = pl.y + pl.h * 0.65f - actor.h * 0.5f;
        actor.vx = actor.vy = 0.f;
    };
    for (Jumper& jumper : jumpers) {
        if (jumper.netCaptured) {
            if (netCastTimer <= 0.f) carry(jumper.a);
        } else if (jumper.netThrown) {
            jumper.netThrowTimer -= dt;
            jumper.a.vy -= G * dt;
            jumper.a.x += jumper.a.vx * dt;
            jumper.a.y += jumper.a.vy * dt;
            if (jumper.netThrowTimer <= 0.f || jumper.a.y < LAVA_Y ||
                jumper.a.y + jumper.a.h > CEIL_Y ||
                jumper.a.x < 0.f || jumper.a.x > worldW) {
                jumper.netThrown = false;
                jumper.dead = true;
                jumper.playerKilled = true;
                ++levelKills;
                if (jumper.rival) announceRivalDefeat();
                triggerImpact(0.72f, jumper.a.x, jumper.a.y + jumper.a.h * 0.5f,
                              0.025f, 0.6f);
                awardPlayerKill(100, jumper.a.x, jumper.a.y + jumper.a.h * 0.5f);
                audio.play(SoundEffect::Stomp);
            }
        }
    }
    for (PatrolEnemy& enemy : patrolEnemies) {
        if (enemy.netCaptured) {
            if (netCastTimer <= 0.f) carry(enemy.a);
        } else if (enemy.netThrown) {
            enemy.netThrowTimer -= dt;
            enemy.a.vy -= G * dt;
            enemy.a.x += enemy.a.vx * dt;
            enemy.a.y += enemy.a.vy * dt;
            if (enemy.netThrowTimer <= 0.f || enemy.a.y < LAVA_Y ||
                enemy.a.y + enemy.a.h > CEIL_Y ||
                enemy.a.x < 0.f || enemy.a.x > worldW) {
                enemy.netThrown = false;
                enemy.dead = true;
                triggerImpact(0.62f, enemy.a.x, enemy.a.y + enemy.a.h * 0.5f,
                              0.02f, 0.5f);
                awardPlayerKill(80, enemy.a.x, enemy.a.y + enemy.a.h * 0.5f);
                audio.play(SoundEffect::Stomp);
            }
        }
    }
}

void Game::Impl::updateNetGrapple(float dt) {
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

bool Game::Impl::startPlatformPull() {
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
    --platformPullCharges; platformPullActive = true;
    audio.play(SoundEffect::PlatformPull);
    return true;
}

bool Game::Impl::createTemporaryBridge() {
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
    --bridgeCharges;
    audio.play(SoundEffect::Bridge);
    return true;
}

void Game::Impl::updatePulledPlatform(float dt) {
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

bool Game::Impl::startCatapult() {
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
    --catapultCharges; catapultActive = true;
    pl.vx = pl.vy = 0;
    pl.grounded = false; pl.ground = -1;
    audio.play(SoundEffect::Catapult);
    return true;
}

void Game::Impl::updateCatapult(float dt) {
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

void Game::Impl::updateFireball(float dt) {
    auto hitJumper = [&](float x, float y) {
        for (Jumper& j : jumpers) {
            if (j.dead) continue;
            if (j.guardian && !prisonGuardAlive) continue;
            if (std::fabs(x - j.a.x) < j.a.w * 0.5f + 14.f &&
                std::fabs(y - (j.a.y + j.a.h * 0.5f)) < j.a.h * 0.5f + 10.f) {
                if (j.guardian) {
                    freePrisoner();
                    triggerImpact(0.45f, j.a.x, j.a.y + j.a.h * 0.5f, 0.012f, 0.45f);
                } else if (j.armor > 0) {
                    j.armor--;
                    j.stun = 0.35f;
                    bonus += 100;
                    triggerImpact(0.48f, j.a.x, j.a.y + j.a.h * 0.5f, 0.018f, 0.5f);
                } else {
                    j.dead = true;
                    j.playerKilled = true;
                    levelKills++;
                    if (j.rival) announceRivalDefeat();
                    triggerImpact(0.76f, j.a.x, j.a.y + j.a.h * 0.5f, 0.04f, 0.85f);
                    awardPlayerKill(100, j.a.x, j.a.y + j.a.h * 0.5f);
                }
                audio.play(SoundEffect::FireImpact);
                return true;
            }
        }
        return false;
    };

    if (fireActive) {
        fireTimer -= dt;
        if (fireTimer <= 0.f) fireActive = false;
    }

    for (std::size_t i = 0; i < playerFireShots.size();) {
        Fireball& shot = playerFireShots[i];
        shot.x += shot.direction * shot.speed * dt;
        shot.lifetime -= dt;
        const bool remove = shot.lifetime <= 0.f || shot.x < 0.f || shot.x > worldW ||
                            hitJumper(shot.x, shot.y);
        if (remove) playerFireShots.erase(playerFireShots.begin() +
                                          static_cast<std::ptrdiff_t>(i));
        else ++i;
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

void Game::Impl::updateEnemyProjectiles(float dt, bool canHitPlayer) {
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

void Game::Impl::freePrisoner() {
    if (!prisonGuardAlive) return;
    prisonGuardAlive = false;
    prisonerFreed = true;
    mythicShadesFreed[static_cast<std::size_t>(std::clamp(level - 1, 0, 9))] = true;
    audio.play(SoundEffect::Rescue);
    rivalMessageSpeaker = "THE CHAINED SHADE";
    rivalMessageTimer = 3.2f;
    if (ghostLifeTimer <= 0) {
        rivalMessage = MythicDialogue::choose(
            level, MythicDialogue::Speaker::SHADE,
            MythicDialogue::Event::CHOICE,
            static_cast<unsigned>(level + mythicRelicsRecovered)).data();
        ghostLifeTimer = GHOST_LIFE_DURATION;
        const Platform& prison = plats[prisonPlatformIndex];
        ghostX = prison.x + prison.w * 0.5f;
        ghostY = prison.y;
    } else {
        rivalMessage = MythicDialogue::choose(
            level, MythicDialogue::Speaker::SHADE,
            MythicDialogue::Event::ARRIVAL,
            static_cast<unsigned>(level + mythicRelicsRecovered)).data();
    }
    dispatchMythicScene(MythicScene::EventKind::CompanionReleased);
    recordMythicBondEvent(MythicMemoryBond::Event::ShadeFreed);
    recordMythicContractBeat(1);
}

void Game::Impl::announceRivalDefeat() {
    bonus += 900;
    rivalDefeatedThisLevel = true;
    mythicWraithsDefeated[static_cast<std::size_t>(std::clamp(level - 1, 0, 9))] = true;
    rivalMessage = MythicDialogue::choose(
        level, MythicDialogue::Speaker::WRAITH,
        MythicDialogue::Event::GATE,
        static_cast<unsigned>(level + rivalEncounters)).data();
    rivalMessageSpeaker = "THE PURSUER";
    rivalMessageTimer = 2.8f;
    dispatchMythicScene(MythicScene::EventKind::BossTransition);
    recordMythicBondEvent(MythicMemoryBond::Event::WraithDefeated);
    recordMythicContractBeat(2);
}

void Game::Impl::setJumperSpawnPoint(Jumper& j) {
    j.spawnX = j.a.x;
    j.spawnY = j.a.y;
    j.spawnPlatform = j.a.ground;
    j.spawnArmor = j.armor;
}

